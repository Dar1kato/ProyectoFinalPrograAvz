#include <string>
#include <iostream>
#include <cstdlib>
#include <cstdint>
#include <cmath>
#include <filesystem>
#include <sys/types.h>

// Librería para leer imágenes
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

using namespace std;

struct maxMin {
    uint8_t maxRed;
    uint8_t minRed;
    uint8_t maxGreen;
    uint8_t minGreen;
    uint8_t maxBlue;
    uint8_t minBlue;
};

maxMin boxValues {
    205,
    150,
    168,
    127,
    137,
    89
};

maxMin tinValues {
    184,
    105,
    186,
    111,
    183,
    111
};

maxMin glassValues {
    210,
    125,
    243,
    126,
    221,
    125
};

// clase para sonidos
class SoundPlayer {
public:
    static void playSound(const string& filename) {
        string command = "afplay \"" + filename + "\"";
        system(command.c_str());
    }
}; 

// clase para analizar imagen
class MaterialAnalizer {
private:
    int boxPixels = 0;
    int tinPixels = 0;
    int glassPixels = 0;
    int plasticPixels = 0;

public:
    // Distancia euclidiana
    int colorDistance(int r, int g, int b, int baseRed, int baseGreen, int baseBlue) {
        return sqrt(pow(baseRed - r, 2) + pow(baseGreen - g, 2) + pow(baseBlue - b, 2));
    }

    // Determinar si un pixel es blanco para el filtro de ruido
    bool isWhitePixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r > 240 && g > 240 && b > 240);
    }
    
    bool isBlackPixel(uint8_t r, uint8_t g, uint8_t b) {
        return (r < 20 && g < 20 && b < 20);
    }
    
    bool inBoxRange(uint8_t r, uint8_t g, uint8_t b) {
        bool red = r < boxValues.maxRed && r > boxValues.minRed;
        bool green = g < boxValues.maxGreen && g > boxValues.minGreen;
        bool blue = b < boxValues.maxBlue && b > boxValues.minBlue;
        
        return red && green && blue;
    }
    
    bool inTinRange(uint8_t r, uint8_t g, uint8_t b) {
        bool red = r < tinValues.maxRed && r > tinValues.minRed;
        bool green = g < tinValues.maxGreen && g > tinValues.minGreen;
        bool blue = b < tinValues.maxBlue && b > tinValues.minBlue;
        
        return red && green && blue;
    }
    
    bool inGlassRange(uint8_t r, uint8_t g, uint8_t b) {
        bool red = r < glassValues.maxRed && r > glassValues.minRed;
        bool green = g < glassValues.maxGreen && g > glassValues.minGreen;
        bool blue = b < glassValues.maxBlue && b > glassValues.minBlue;
        
        return red && green && blue;
    }
    
    string getWinner() {
        if (boxPixels   > tinPixels && boxPixels   > glassPixels && boxPixels   > plasticPixels) return "Cartón";
        if (tinPixels   > boxPixels && tinPixels   > glassPixels && tinPixels   > plasticPixels) return "Lata";
        if (glassPixels > boxPixels && glassPixels > tinPixels   && glassPixels > plasticPixels) return "Vídrio";
        return "Plástico";
    }

    
    // Constructor
    MaterialAnalizer(){}

    // Analiza la imagen
    void analyze(uint8_t* image, int width, int height) {
        for (int i = 0; i < width * height * 3; i += 3) {
            uint8_t r = image[i];
            uint8_t g = image[i + 1];
            uint8_t b = image[i + 2];    
        
            if (isWhitePixel(r, g, b) || isBlackPixel(r, g, b)) {
                continue;
            }
            
            if (inBoxRange(r, g, b)) boxPixels++;
            else if (inTinRange(r,g, b)) tinPixels++;
            else if (inGlassRange(r, g, b)) glassPixels++;
            else plasticPixels++;
        }
        
        cout << getWinner() << endl;
    }
};

// clase para imágenes
class Image {
private:
    string file;
    int width, height, bpp;
    uint8_t* data;

public:
    Image(const string& path)
        : file(path), width(0), height(0), bpp(0), data(NULL)
    {}

    bool load() {
        data = stbi_load(file.c_str(), &width, &height, &bpp, 3);
        if (!data) {
            cerr << "Error al cargar la imagen: " << endl;
            return false;
        }
        return true;
    }

    void show() const {
        string openCommand = "open \"" + file + "\"";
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
    void run() {
        for (const auto & entry : filesystem::directory_iterator("imagenes")) {

            cout << entry.path().string() << endl;
            Image image(entry.path().string());

            if (!image.load()) {
                cerr << "No se pudo cargar " << entry.path() << endl;
                continue;
            }

            MaterialAnalizer analyzer;
            analyzer.analyze(image.getData(), image.getWidth(), image.getHeight());

            cout << endl;
        }
    }
};

// main
int main() {
    ImageProcessor app;
    app.run();
    return 0;
}
