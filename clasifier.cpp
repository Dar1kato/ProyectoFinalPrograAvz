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
    int boxPixels = 0;
    int tinPixels = 0;
    int glassPixels = 0;
    int plasticPixels = 0;
    RGBData imageValues;

public:
    int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
        '''
        Formula de Distancia Euclidiana para calcular la diferencia entre dos colores
        '''
        return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
    }

    bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
        '''
        Detección de pixel blanco para el filtro de ruido
        '''
        return (r > 240 && g > 240 && b > 240);
    }

    bool isBlackPixel(uint8_t r, uint8_t g, uint8_t b) {
        '''
        Detección de pixel negro para el filtro de ruido
        '''
        return (r < 20 && g < 20 && b < 20);
    }

    bool noiseFilter(uint8_t r, uint8_t g, uint8_t b) {
        '''
        Filtro de ruido
        '''
        return isWhitePixel(r, g, b) || isBlackPixel(r, g, b);
    }
        
    MaterialAnalizer(){}

    RGBData getAverageRGB(uint8_t* image, int width, int height) {
        '''
        Función para obener los valores RGB promedio de la imagen
        '''

        // Valores totales RGB
        long totalR = 0;
        long totalF = 0;
        long totalB = 0;

        // Total de pixeles analizados
        long total = 0;

        // Iterrar por cada pixel de la imagen para obtener sus colores
        for (int i = 0; i < width * height * 3; i += 3) {
            uint8_t r = image[i];
            uint8_t g = image[i + 1];
            uint8_t b = image[i + 2];
           
            // Filtro de ruido
            if (noiseFilter(r, g, b)) continue;
           
            totalR += r;
            totalG += g;
            totalB += b;
            total++;
        }

        return {
                totalR / total,
                totalG / total,
                totalB / total
            };
    }

    string getWinner(int boxValue, int tinValue, int glassValue) {
        '''
        Función para obtener el material con la menor diferencia
        '''
        if (boxValue < tinValue && boxValue < glassValue) return "Cartón";
        else if (tinValue < boxValue && tinValue < glassValue) return "Lata";
        else if (glassValue < boxValue && glassValue < tinValue) return "Vídrio";
    }

    void analyzeImage(uint8_t* image, int width, int height) {
        '''
        Función para realizar el análisis de la imagen
        '''
        RGBData imageRGB = getAverageRGB(image, width, height);

        int boxDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 177, 147, 116);
        int tinDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 136, 138, 135);
        int glasDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 165, 194, 183);

        cout << "Valores RGB promedio: " << endl;
        cout << "R: " << imageRGB.r << " | G: " << imageRGB.g << " | B: " << imageRGB.b << endl;
        cout << "Material detectado: " << getWinner(boxDistance, tinDistance, glasDistance) << endl;
    }
};

// Clase para imágenes
class Image {
private:
    string filename;
    int width, height, bpp;
    uint8_t* data;

public:
    Image(const string& name, bool debug = false)
        : filename(name + ".png"), width(0), height(0), bpp(0), data(NULL)
    {}

    Image(const string& name)
        : filename(name), width(0), height(0), bpp(0), data(NULL) 
    {}


    bool load() {
        '''
        Función para cargar imagen
        '''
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
        '''
        Función para liberar la memoria de la imagen
        '''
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
        '''
        Función para correr el procesador de imagenes en modo debug (imagen por imagen)
        '''
        string name;
        cout << "Ingresa el nombre de la foto (sin extensión): ";
        getline(cin, name);

        Image image(name, true);

        if (!image.load()) return;

        MaterialAnalizer analyzer;
        analyzer.analyzeImage(image.getData(), image.getWidth(), image.getHeight());
    }

    void run() {
        for (const auto & entry : filesystem::directory_iterator("imagenes")) {
            '''
            Función para correr el procesador de imagenes
            '''

            cout << entry.path().string() << endl;
            Image image(entry.path().string());

            if (!image.load()) {
                cerr << "No se pudo cargar " << entry.path() << endl;
                continue;
            }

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
