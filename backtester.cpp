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

const int GLOBAL_TEST_SIZE = 5; // Variable para controlar el tamaño de las muestras para el backtest (sugerencia minima de 5)

class BackTester {
    RGBData samples[GLOBAL_TEST_SIZE]; // Lista de muestras de imagenes
    int width, height, bpp; // Datos de las imagenes

    public:
        BackTester() {}

        // Determinar si un pixel es blanco para el filtro de ruido
        bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
            return (r > 240 && g > 240 && b > 240);
        }

        int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
            return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
        }
        
        // Obtener los valores RGB de la imagen
        void getRGB(const string& filename, int test) {

            // Cargar imagen
            uint8_t* rgb_image = stbi_load(filename.c_str(), &width, &height, &bpp, 3);
            if (!rgb_image) {
                cerr << "No se pudo cargar la imagen: " << filename << endl;
                return;
            }
              
            // Inicializar valores de pixeles
            long total_r = 0;
            long total_g = 0;
            long total_b = 0;

            long total_valid = 0;

            // Iterrar por cada pixel de la imagen para obtener sus colores
            for (int i = 0; i < width * height * 3; i += 3) {
                uint8_t r = rgb_image[i];
                uint8_t g = rgb_image[i + 1];
                uint8_t b = rgb_image[i + 2];
               
                // Filtro de blancos (para fondo)
                if (isWhitePixel(r, g, b)) {
                    continue;
                }
               
                // Obtener los valores totales para cada RGB
                total_r += r;
                total_g += g;
                total_b += b;
                total_valid++;
            }

            // Liberar la imagen
            stbi_image_free(rgb_image);

            // Añadir los valores promedio RGB a la lista de muestras
            samples[test] = {
                total_r / total_valid,
                total_g / total_valid,
                total_b / total_valid
            };
        }

        RGBData getMaxThreshold() {
            uint8_t maxRed = 0;
            uint8_t maxGreen = 0;
            uint8_t maxBlue = 0;

            for (int i = 0; i < GLOBAL_TEST_SIZE; i++) {
                uint8_t red = samples[i].r;
                uint8_t green = samples[i].g;
                uint8_t blue = samples[i].b;
                
                red > maxRed ? maxRed = red : maxRed;
                
                green > maxGreen ? maxGreen = green : maxGreen;
                
                blue > maxBlue ? maxBlue = blue : maxBlue;
            }

            return {
                maxRed,
                maxGreen,
                maxBlue
            };
        }
        
        RGBData getMinThreshold() {
            uint8_t minRed = 255;
            uint8_t minGreen = 255;
            uint8_t minBlue = 255;
            
            for (int i = 0; i < GLOBAL_TEST_SIZE; i++) {
                uint8_t red = samples[i].r;
                uint8_t green = samples[i].g;
                uint8_t blue = samples[i].b;
                
                red < minRed ? minRed = red : minRed;
                
                green < minGreen ? minGreen = green : minGreen;
                
                blue < minBlue ? minBlue = blue : minBlue;
            }
            
            return {
                minRed,
                minGreen,
                minBlue
            };
        }

        // Procesar archivos
        void processFiles(string path) {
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

        // Getters de los valores de color promedio entre las muestras
        long getAverageRed() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].r; return sum / GLOBAL_TEST_SIZE;
        }

        long getAverageBlue() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].b; return sum / GLOBAL_TEST_SIZE;
        }

        long getAverageGreen() {
            long sum = 0; for (int i = 0; i < GLOBAL_TEST_SIZE; i++) sum += samples[i].g; return sum / GLOBAL_TEST_SIZE;
        }

        // Getter del valor primedio de los colores
        RGBData getAverageRGB() {
            return {
                getAverageRed(),
                getAverageGreen(),
                getAverageBlue()
            };
        }

        void backtest() {
            BackTester btCarton, btLata, btVidrio;

            // Procesar las imagenes a los objetos de prueba
            btCarton.processFiles("backtest/carton");
            btVidrio.processFiles("backtest/vidrio");
            btLata.processFiles("backtest/lata");

            // Test de Carton
            cout << "Colores promedio del test de Cartón: " << endl;
            cout << "R: " << btCarton.getAverageRed() << " | G: " << btCarton.getAverageGreen() << " | B: " << btCarton.getAverageBlue() << endl;
            cout << "Valores Máximos Cartón: " << endl;
            cout << "R: " << btCarton.getMaxThreshold().r << " | G: " << btCarton.getMaxThreshold().g << " | B: " << btCarton.getMaxThreshold().b << endl;
            cout << "Valores Minimos Cartón: " << endl;
            cout << "R: " << btCarton.getMinThreshold().r << " | G: " << btCarton.getMinThreshold().g << " | B: " << btCarton.getMinThreshold().b << endl << endl;
            btCarton.writeResults(btCarton.getAverageRGB(), "backtestCarton.txt");

            // Test de Lata
            cout << "Colores promedio del test de Lata: " << endl;
            cout << "R: " << btLata.getAverageRed() << " | G: " << btLata.getAverageGreen() << " | B: " << btLata.getAverageBlue() << endl;
            cout << "Valores Máximos Lata: " << endl;
            cout << "R: " << btLata.getMaxThreshold().r << " | G: " << btLata.getMaxThreshold().g << " | B: " << btLata.getMaxThreshold().b << endl;
            cout << "Valores Minimos lata: " << endl;
            cout << "R: " << btLata.getMinThreshold().r << " | G: " << btLata.getMinThreshold().g << " | B: " << btLata.getMinThreshold().b << endl << endl;
            btLata.writeResults(btLata.getAverageRGB(), "backtestLata.txt");

            // Test de Vidrio
            cout << "Colores promedio del test de Vidrio: " << endl;
            cout << "R: " << btVidrio.getAverageRed() << " | G: " << btVidrio.getAverageGreen() << " | B: " << btVidrio.getAverageBlue() << endl;
            cout << "Valores Máximos Vidrio: " << endl;
            cout << "R: " << btVidrio.getMaxThreshold().r << " | G: " << btVidrio.getMaxThreshold().g << " | B: " << btVidrio.getMaxThreshold().b << endl;
            cout << "Valores Minimos Vidrio: " << endl;
            cout << "R: " << btVidrio.getMinThreshold().r << " | G: " << btVidrio.getMinThreshold().g << " | B: " << btVidrio.getMinThreshold().b << endl << endl;
            btVidrio.writeResults(btVidrio.getAverageRGB(), "backtestVidrio.txt");
        }
};

int main() {
	BackTester b;
	b.backtest();

	return 0;
}
