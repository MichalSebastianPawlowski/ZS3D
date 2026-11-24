#ifndef LOADMAP_H
#define LOADMAP_H

#include<fstream>
#include<iostream>

const int height = 20;
const int width = 20;

class Map{
public:
    char mapChar[height][width];

    Map(const char* mapPath){
        std::ifstream mapFile(mapPath);
        if(!mapFile.is_open()){
            std::cout << "ERROR::MAP:FILE_NOT_SUCCESSFULLY_READ" << std::endl;
        }
        for(int y = 0; y < height; y++){
            for(int x = 0; x < width; x++){
                mapFile.get(mapChar[y][x]);
            }
            mapFile.ignore(1000, '\n');
        }
        mapFile.close();
    }
};

#endif // LOADMAP_H
