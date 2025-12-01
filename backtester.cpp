#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <string>
#include <stdint.h>
#include <filesystem>
#include <sys/types.h>
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#include "rgbdata.h"

using namespace std;

const int GLOBAL_TEST_SIZE = 5;  // Variable para controlar el tamaño de las muestras para el backtest (sugerencia minima de 5)

class BackTester {
    RGBData samples[GLOBAL_TEST_SIZE];  // Lista de muestras de imagenes
    double variances[GLOBAL_TEST_SIZE];    // Lista de varianzas
    int histR[256] = {0};
    int histG[256] = {0};
    int histB[256] = {0};

    int width, height, bpp; // Datos de las imagenes

    public:
        BackTester() {}

        // Determinar si un pixel es blanco
        bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
            return (r > 240 && g > 240 && b > 240);
        }

        // Determinar si un pixel es negro
        bool isBlackPixel(uint8_t r, uint8_t g, uint8_t b) {
            return (r < 20 && g < 20 && b < 20);
        }

        // Filtro de ruido
        bool noiseFilter(uint8_t r, uint8_t g, uint8_t b) {
            return isWhitePixel(r, g, b) || isBlackPixel(r, g, b);
        }

        // Obtener la distancia euclidiana
        int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
            return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
        }

        // Borrar los datos existentes del histograma
        void resetHistograms() {
            for (int i = 0; i < 256; i++) {
                histR[i] = histG[i] = histB[i] = 0;
            }
        }

        // Obtener varianza de la imagen
        double getVariance(long totalPixels) {
            if (totalPixels == 0) return 0;
        
            // Inicializar la media de los colores
            double meanR = 0;
            double meanG = 0;
            double meanB = 0;
        
            // Calcular medias
            for (int i = 0; i < 256; i++) {
                meanR += histR[i] * i;
                meanG += histG[i] * i;
                meanB += histB[i] * i;
            }
            meanR /= totalPixels;
            meanG /= totalPixels;
            meanB /= totalPixels;
        
            // Calcular varianza total
            double colorVar = 0;
            for (int i = 0; i < 256; i++) {
                colorVar += histR[i] * pow(i - meanR, 2);
                colorVar += histG[i] * pow(i - meanG, 2);
                colorVar += histB[i] * pow(i - meanB, 2);
            }
        
            return colorVar / (totalPixels * 3);
        }

        // Obtener los valores RGB de la imagen
        void getRGB(const string& filename, int test) {

            // Borrar los datos pasados del histograma
            resetHistograms();

            // Cargar imagen
            uint8_t* rgbImage = stbi_load(filename.c_str(), &width, &height, &bpp, 3);
            if (!rgbImage) {
                cerr << "No se pudo cargar la imagen: " << filename << endl;
                return;
            }
              
            // Inicializar valores de pixeles
            long totalR = 0;
            long totalG = 0;
            long totalB = 0;

            // Inicializar total de pixeles
            long totalValid = 0;

            // Iterrar por cada pixel de la imagen para obtener sus colores
            for (int i = 0; i < width * height * 3; i += 3) {
                uint8_t r = rgbImage[i];
                uint8_t g = rgbImage[i + 1];
                uint8_t b = rgbImage[i + 2];
               
                // Filtro de blancos (para fondo)
                if (noiseFilter(r, g, b)) { continue; }

                // Llenar histogramas
                histR[r]++;
                histG[g]++;
                histB[b]++;
               
                // Obtener los valores totales para cada RGB
                totalR += r;
                totalG += g;
                totalB += b;
                totalValid++;
            }

            // Liberar la imagen
            stbi_image_free(rgbImage);

            // Añadir los valores promedio RGB a la lista de muestras
            samples[test] = {
                totalR / totalValid,
                totalG / totalValid,
                totalB / totalValid
            };

            // Añadir la varianza a la lista de varianzas
            variances[test] = getVariance(totalValid);
        }

        // Procesar archivos
        void processFiles(string path) {
            // Inicializar el indice de test actual
            int test = 0;

            // Iterrar por los archivos de la varpetas de backtest (sacado de StackOverflow)
            for (const auto & entry : filesystem::directory_iterator(path)) {
                if (test >= GLOBAL_TEST_SIZE) break;
                getRGB(entry.path().string(), test);
                test++;
            }

        }

        // Escritura de archivos con los valores promedio
        void writeResults(RGBData data, string filename) {
            ofstream exit(filename, ios::app);

            if (!filesystem::exists(filename)) {
                    exit << "R\t G\t B" << endl;
                }

            exit << data.r << "\t" << data.g << "\t" << data.b << endl;

            exit.close();
        }

        // Getter del valor R promedio
        long getAverageRed() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].r; return sum / GLOBAL_TEST_SIZE;
        }

        // Getter del valor G promedio
        long getAverageGreen() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].g; return sum / GLOBAL_TEST_SIZE;
        }

        // Getter del valor B promedio
        long getAverageBlue() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].b; return sum / GLOBAL_TEST_SIZE;
        }

        // Getter del valor primedio de los colores
        RGBData getAverageRGB() {
            return {
                getAverageRed(),
                getAverageGreen(),
                getAverageBlue()
            };
        }

        // Getter de la varianza promedio de las imagenes
        double getAverageVariance() {
            double sum = 0;
            for (int i = 0; i < GLOBAL_TEST_SIZE; i++) {
                sum += variances[i];
            }
            return sum / GLOBAL_TEST_SIZE;
        }
};

int main() {
    BackTester btCarton, btLata, btVidrio, btPlastico;

	// Procesar las imagenes a los objetos de prueba
    btCarton.processFiles("backtest/carton");
    btVidrio.processFiles("backtest/vidrio");
    btLata.processFiles("backtest/lata");
    btPlastico.processFiles("backtest/plastico");

    // Test de Carton
    cout << "Colores promedio del test de Cartón: " << endl;
    cout << "R: " << btCarton.getAverageRed() << " | G: " << btCarton.getAverageGreen() << " | B: " << btCarton.getAverageBlue() << endl;
    cout << "Varianza promedio: " << btCarton.getAverageVariance() << endl;
    btCarton.writeResults(btCarton.getAverageRGB(), "backtestData/backtestCarton.txt");

    // Test de Lata
    cout << "Colores promedio del test de Lata: " << endl;
    cout << "R: " << btLata.getAverageRed() << " | G: " << btLata.getAverageGreen() << " | B: " << btLata.getAverageBlue() << endl;
    cout << "Varianza promedio: " << btLata.getAverageVariance() << endl;
    btLata.writeResults(btLata.getAverageRGB(), "backtestData/backtestLata.txt");
    
    // Test de Vidrio
    cout << "Colores promedio del test de Vidrio: " << endl;
    cout << "R: " << btVidrio.getAverageRed() << " | G: " << btVidrio.getAverageGreen() << " | B: " << btVidrio.getAverageBlue() << endl;
    cout << "Varianza promedio: " << btVidrio.getAverageVariance() << endl;
    btVidrio.writeResults(btVidrio.getAverageRGB(), "backtestData/backtestVidrio.txt");

    // Test de Plástico
    cout << "Test de Plástico: " << endl;
    cout << "Varianza promedio: " << btPlastico.getAverageVariance() << endl;
	return 0;
}
