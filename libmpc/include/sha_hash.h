#include "openssl/sha.h"
#include <string>

class ShaHash
{
private:
    /* data */
public:
    ShaHash(/* args */);
    ~ShaHash();

    int GenerateSHA256(const std::string filename, std::string& result);
};
