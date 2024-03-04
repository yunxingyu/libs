#include "sha_hash.h"
#include <iostream>
#include <fstream>

ShaHash::ShaHash(/* args */)
{
}

ShaHash::~ShaHash()
{
}

int ShaHash::GenerateSHA256(const std::string filename, std::string& result)
{
    std::ifstream fin;
    
    fin.open(filename, std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        std::cerr << "open " + filename + " failed" << std::endl;
        return -1;
    }

    char buffer[2048] = {0};
    unsigned char hash[SHA256_DIGEST_LENGTH] = {0};
    SHA256_CTX ctx;

    SHA256_Init(&ctx);
    while ( !fin.eof() ) {
        fin.read(buffer, sizeof(buffer));
        SHA256_Update(&ctx, buffer, fin.gcount());
    };
    SHA256_Final(hash, &ctx);

    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        sprintf(buffer,"%02x",hash[i]);
        result = result + buffer;
    }

    return 0;
}