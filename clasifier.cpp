#include <iostream>
#include <string>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include "rgbdata.h"
#include <filesystem>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;

// Clase para reproducción de sonidos
class SoundPlayer {
public:
    static void playSound(const string& filename) {
        string command = "afplay \"" + filename + "\"";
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
        if (isPlastic) return "Plástico";                                               // Evaluar si es Plastico
        else if (boxValue < tinValue && boxValue < glassValue) return "Cartón";         // Evaluar si es Carton
        else if (tinValue < boxValue && tinValue < glassValue) return "Lata";           // Evaluar si es Lata
        else if (glassValue < boxValue && glassValue < tinValue) return "Vídrio";       // Evaluar si es Vidrio
        else return "Error";
    }


    // Analizar la imagen
    void analyzeImage(uint8_t* image, int width, int height) {
        RGBData imageRGB = getAverageRGB(image, width, height);

        int boxDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 178, 148, 117);     // Distancia Euclidiana al Carton (datos del backtest)
        int tinDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 140, 141, 138);     // Distancia Euclidiana al Lata (datos del backtest)
        int glasDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 178, 209, 198);    // Distancia Euclidiana al Vidrio (datos del backtest)
        bool isPlastic = plasticDetection();                                                    // Detección de plastico

        // Realizar identificación
        cout << "Material detectado: " << calculateMateral(boxDistance, tinDistance, glasDistance, isPlastic) << endl;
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
    void runTest() {
        string name;
        cout << "Ingresa el nombre de la foto (sin extensión): ";
        getline(cin, name);

        Image image(name );

        if (!image.load()) return;

        MaterialAnalizer analyzer;
        analyzer.analyzeImage(image.getData(), image.getWidth(), image.getHeight());
    }

    void run() {
        // Iterar por los archivos de la carpeta de imagens (sacado de StackOverflow)
        for (const auto & entry : filesystem::directory_iterator("/imagenes")) {
            cout << entry.path().string() << endl;
            Image image(entry.path().string());

            if (!image.load()) return;

            MaterialAnalizer analyzer;
            analyzer.analyzeImage(image.getData(), image.getWidth(), image.getHeight());

            cout << endl;
        }
    }
};

int main() {
    ImageProcessor app;
    app.run();
    return 0;
}
