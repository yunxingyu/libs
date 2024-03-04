#ifndef RSAENC_H
#define RSAENC_H

#include <inttypes.h>
#include "openssl/rsa.h"
#include "openssl/pem.h"
#include "openssl/err.h"

//本类只实现了使用私钥加密的功能
class RsaEncDec
{
public:
    RsaEncDec();
    ~RsaEncDec();

    bool InitPriKey(const char* filePath);
    bool InitPriKeyFormString(const char* keyStr);
    int DoEncryptWithPriKey(uint8_t *inbuf, int len,uint8_t * out,int maxOutLen);

    bool InitPubKey(const char* filePath);
    bool InitPubKeyFormString(const char* keyStr);
    int DoDecryptWithPubKey(uint8_t *inbuf, int len,uint8_t * out,int maxOutLen);

	static bool DecFile(const char* pubKey,const char* sourceFile,const char* dstFile);

private:
    RSA* mRsaPri;
    int mRsaPriLen;

    RSA* mRsaPub;
    int mRsaPubLen;
};

#endif // RSAENC_H
