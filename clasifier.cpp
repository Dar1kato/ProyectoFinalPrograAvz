// Librerías normales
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

/**
 * Clase para reproducir sonidoe
 * 
 */
class SoundPlayer {
public:
    static void playSound(const string& filename) {
        string command = "afplay \"" + filename + "\"";
        system(command.c_str());
    }
}; 


class MaterialAnalizer {
    int boxPixels = 0;
    int tinPixels = 0;
    int glassPixels = 0;
    int plasticPixels = 0;
    RGBData imageValues;

public:
    // Distancia euclidiana
    int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
        return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
    }

    // Determinar si un pixel es blanco para el filtro de ruido
    bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r > 240 && g > 240 && b > 240);
    }

    // Determinar si un pixel es negro para el filtro de ruido
    bool isBlackPixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r < 20 && g < 20 && b < 20);
    }
        
    // Constructor
    MaterialAnalizer(){}

    // Analiza la imagen
    RGBData getAverageRGB(uint8_t* image, int width, int height) {
        long total_r = 0;
        long total_g = 0;
        long total_b = 0;
        long total_valid = 0;

        // Iterrar por cada pixel de la imagen para obtener sus colores
        for (int i = 0; i < width * height * 3; i += 3) {
            uint8_t r = image[i];
            uint8_t g = image[i + 1];
            uint8_t b = image[i + 2];
           
            // Filtro de blancos (para fondo)
            if (isWhitePixel(r, g, b) || isBlackPixel(r, g, b)) {
                continue;
            }
           
            // Obtener los valores totales para cada RGB
            total_r += r;
            total_g += g;
            total_b += b;
            total_valid++;
        }

        return {
                total_r / total_valid,
                total_g / total_valid,
                total_b / total_valid
            };
    }

    string getWinner(int boxValue, int tinValue, int glassValue) {
        if (boxValue < tinValue && boxValue < glassValue) return "Cartón";
        else if (tinValue < boxValue && tinValue < glassValue) return "Lata";
        else if (glassValue < boxValue && glassValue < tinValue) return "Vídrio";
    }

    void analyzeImage(uint8_t* image, int width, int height) {
        RGBData imageRGB = getAverageRGB(image, width, height);

        int boxDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 177, 147, 116);
        int tinDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 136, 138, 135);
        int glasDistance = colorDistance(imageRGB.r, imageRGB.g, imageRGB.b, 165, 194, 183);

        cout << "Valores RGB promedio: " << endl;
        cout << "R: " << imageRGB.r << " | G: " << imageRGB.g << " | B: " << imageRGB.b << endl;
        cout << "Material detectado: " << getWinner(boxDistance, tinDistance, glasDistance) << endl;
    }
};

// clase para imágenes
class Image {
private:
    string filename;
    int width, height, bpp;
    uint8_t* data;

public:
    Image(const string& name)
        //: filename(name + ".png"), width(0), height(0), bpp(0), data(NULL)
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

    void show() const {
        string openCommand = "open \"" + filename + "\"";
        system(openCommand.c_str());
    }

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

// clase principal
class ImageProcessor {
public:
    void runTest() {
        string name;
        cout << "Ingresa el nombre de la foto (sin extensión): ";
        getline(cin, name);

        Image image(name);
        image.show();

        if (!image.load()) return;

        MaterialAnalizer analyzer;
        analyzer.analyzeImage(image.getData(), image.getWidth(), image.getHeight());
    }

    void run() {
        for (const auto & entry : filesystem::directory_iterator("imagenes")) {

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
