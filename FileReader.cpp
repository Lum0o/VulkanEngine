#include "FileReader.h"

#include <assimp/Importer.hpp>      // C++ importer interface
#include <assimp/scene.h>           // Output data structure
#include <assimp/postprocess.h>     // Post processing flags

#include "utils/utils.h"

const aiScene* FileReader::ReadFile(std::string filePath)
{
    //Create the Importer
    Assimp::Importer importer;
    
    const aiScene* scene = importer.ReadFile(filePath, 0);
    
    if (!scene)
    {
        ShowError(importer.GetErrorString());
        return nullptr;
    }
    
    return scene;
}
