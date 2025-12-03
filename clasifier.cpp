// librerias estándar
#include <iostream>
#include <string>
#include <fstream>
// system
#include <cstdlib>
// tipos enteros con tamaño definido (uint8_t)
#include <cstdint>
// para funciones como sqrt y pow
#include <cmath>
#include "rgbdata.h"
// manejo de archivos
#include <filesystem>

// librería para imágenes
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;

// limpia terminal
void clear() {
    system("clear");
}

const int GLOBAL_TEST_SIZE = 5;  // Variable para controlar el tamaño de las muestras para el backtest (sugerencia minima de 5)

class BackTester {
    RGBData samples[GLOBAL_TEST_SIZE];  // Lista de muestras de imagenes
    double variances[GLOBAL_TEST_SIZE];    // Lista de varianzas
    // histogramas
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

            // Iterar por cada pixel de la imagen para obtener sus colores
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

            // Liberar memoria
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

            // Iterar por los archivos de la varpetas de backtest (sacado de StackOverflow)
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

        // Getter del valor promedio de los colores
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

        void run() {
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
        }
};

// Clase para reproducción de sonidos
class SoundPlayer {
public:
    static void playSound(const string& filename) {
        string command = "ffplay -nodisp -autoexit -loglevel quiet \"" + filename + "\"";
        system(command.c_str());
    }
}; 


// Clase para análisis y detección de material en una imagen
class MaterialAnalizer {
    int histR[256] = {0};
    int histG[256] = {0};
    int histB[256] = {0};

    RGBData imageValues;

public:
    friend SoundPlayer;
    // Calcular distancia euclidiana
    int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
        return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
    }

    // Detectar pixel blanco
    bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r > 240 && g > 240 && b > 240);
    }

    // Detectar pixel negro
    bool isBlackPixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r < 20 && g < 20 && b < 20);
    }

    // Filtro de ruido
    bool noiseFilter(uint8_t r, uint8_t g, uint8_t b) {
        return isWhitePixel(r, g, b) || isBlackPixel(r, g, b);
    }
        
    MaterialAnalizer(){}

    // Detección de plastico por varianza
    bool plasticDetection() {
        int totalPixels = 0;
        for (int i = 0; i < 256; i++) {
            totalPixels += histR[i];
        }

        // Inicializar valores de las medias
        double meanR = 0;
        double meanG = 0;
        double meanB = 0;

        // Obtener valores de las medias
        for (int i = 0; i < 256; i++) {
            meanR += histR[i] * i;
            meanG += histG[i] * i;
            meanB += histB[i] * i;
        }
        meanR /= totalPixels;
        meanG /= totalPixels;
        meanB /= totalPixels;

        // Inicializar la varianza total
        double colorVar = 0;

        // Calcular varianzas
        for (int i = 0; i < 256; i++) {
            colorVar += histR[i] * pow(i - meanR, 2);
            colorVar += histG[i] * pow(i - meanG, 2);
            colorVar += histB[i] * pow(i - meanB, 2);
        }
        colorVar /= (totalPixels * 3);

        // Comparar con la varianza promedio del plastico (backtest)
        return colorVar > 5500;
    }

    RGBData getAverageRGB(uint8_t* image, int width, int height) {
        // Valores totales RGB
        long totalR = 0;
        long totalG = 0;
        long totalB = 0;

        // Total de pixeles analizados
        long totalValue = 0;

        // Iterrar por cada pixel de la imagen para obtener sus colores
        for (int i = 0; i < width * height * 3; i += 3) {
            uint8_t r = image[i];
            uint8_t g = image[i + 1];
            uint8_t b = image[i + 2];
           
            // Filtro de ruido
            if (noiseFilter(r, g, b)) continue;
           
            // Añadir datos al histograma
            histR[r]++;
            histG[g]++;
            histB[b]++;
            
            // Agregar el valor al conteo final por pixel
            totalR += r;
            totalG += g;
            totalB += b;
            totalValue++;
        }

        // Devolver valores RGB promedio
        return {
                totalR / totalValue,
                totalG / totalValue,
                totalB / totalValue
            };
    }

    string calculateMateral(int boxValue, int tinValue, int glassValue, bool isPlastic) {
        if (isPlastic) {
            SoundPlayer::playSound("audios/plastico.m4a");
            return "Plástico";
        }                                            
        else if (boxValue < tinValue && boxValue < glassValue) {
            SoundPlayer::playSound("audios/carton.m4a");
            return "Cartón";
        }     
        else if (tinValue < boxValue && tinValue < glassValue) {
            SoundPlayer::playSound("audios/aluminio.m4a");
            return "Lata";
        }         
        else if (glassValue < boxValue && glassValue < tinValue) {
            SoundPlayer::playSound("audios/vidrio.m4a");
            return "Vídrio";    
        } 
        else return "Error";
    }

    // función para recomendaciones
    void recommend(string material) {
        if (material == "Cartón") {
            ifstream file("recomendaciones/carton.txt"); // archivo con recomendaciones
            string line;

            while(getline(file, line)) {
                cout << line << endl;
            }

            file.close();

        } else if (material == "Lata") {
            ifstream file("recomendaciones/lata.txt");
            string line;

            while(getline(file, line)) {
                cout << line << endl;
            }

            file.close();
        } else if (material == "Vidrio") {
            ifstream file("recomendaciones/vidrio.txt");
            string line;

            while(getline(file, line)) {
                cout << line << endl;
            }

            file.close();
        } else {
            ifstream file("recomendaciones/plastico.txt");
            string line;

            while(getline(file, line)) {
                cout << line << endl;
            }

            file.close();
        }
    }

    // Analizar la imagen
    void analyzeImage(uint8_t* image, int width, int height) {
        RGBData imageRGB = getAverageRGB(image, width, height);

        int boxDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 178, 148, 117);           // Distancia Euclidiana al Carton (datos del backtest)
        int tinDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 140, 141, 138);           // Distancia Euclidiana al Lata (datos del backtest)
        int glasDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 178, 209, 198);    // Distancia Euclidiana al Vidrio (datos del backtest)
        bool isPlastic = plasticDetection();                                                                            // Detección de plastico

        // Realizar identificación
        string result = calculateMateral(boxDistance, tinDistance, glasDistance, isPlastic);
        cout << "Material detectado: " << result << endl;
        cout << "Recomendación: ";
        recommend(result);
    }
};

// Clase para imágenes
class Image {
private:
    string filename;
    int width, height, bpp;
    uint8_t* data;

public:
    Image(const string& name)
        : filename(name), width(0), height(0), bpp(0), data(NULL) 
    {}

    bool load() {
        data = stbi_load(filename.c_str(), &width, &height, &bpp, 3);
        if (!data) {
            cerr << "Error al cargar la imagen: " << filename << endl;
            return false;
        }
        return true;
    }

    // Getters
    uint8_t* getData() const { return data; }
    int getWidth() const { return width; }
    int getHeight() const { return height; }

    void free() {
        if (data) stbi_image_free(data);
    }

    ~Image() {
        free();
    }
};

// Clase principal
class ImageProcessor {
public:
    void processImage() {
        string name;
        cout << "Ingresa nombre de la imagen (sin extensión): ";
        cin >> name;

        Image image(name + ".png");

        if (!image.load()) return;

        MaterialAnalizer analyzer;
        analyzer.analyzeImage(image.getData(), image.getWidth(), image.getHeight());
    }
};

int main() {
    ImageProcessor ip;
    BackTester bkt;

    int points = 0;
    int runs = 0;

    // menu principal
    while(true) {
        clear();
        cout << "1. Realizar backtest" << endl;
        cout << "2. Analizar imagen" << endl;
        cout << "3. Obtener porcentaje de aciertos" << endl;
        cout << "0. Salir" << endl;

        int choice;
        cout << "Ingrese su opción: ";
        cin >> choice;

        switch(choice) {
            case 1:
                clear();
                bkt.run();
                
                cout << "Presione ENTER para continuar...";
                cin.ignore();
                cin.get();
                break;

            case 2: {
                clear();
                ip.processImage();

                char choice;
                cout << "¿La predicción fue correcta? (s/n): ";
                cin >> choice;

                if (choice == 's') { points++; }

                runs++;

                break;
            }

            case 3:
                cout << "El clasificador obtuvo un porcentaje de exactitud de: " << (points / runs) * 100 << "% " << endl;
                cout << points << "/" << runs << endl;
            case 0:
                return 0;
        }
    }
}