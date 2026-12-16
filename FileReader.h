#pragma once
#include <string>

struct aiScene;

class FileReader
{
public:
    const aiScene* ReadFile(std::string filePath);
    
private:
};
