#include "rsaencdec.h"
#include "md5.h"
#include <fstream>
#include <memory.h>
#include <stdio.h>

RsaEncDec::RsaEncDec() {
    mRsaPri = NULL;
    mRsaPub = NULL;
    mRsaPriLen = 0;
    mRsaPubLen = 0;
}

RsaEncDec::~RsaEncDec() {
    if (mRsaPri) {
        RSA_free(mRsaPri);
        mRsaPri = NULL;
    }

    if (mRsaPub) {
        RSA_free(mRsaPub);
        mRsaPub = NULL;
    }
}

bool RsaEncDec::InitPriKey(const char *filePath) {
    FILE *file = NULL;
    // 1.打开秘钥文件
    if ((file = fopen(filePath, "r")) == NULL) {
        return false;
    }

    // 2.从私钥中获取 加密的秘钥
    if ((mRsaPri = PEM_read_RSAPrivateKey(file, NULL, NULL, NULL)) == NULL) {
        ERR_print_errors_fp(stdout);
        fclose(file);
        return false;
    }

    // 3.获取秘钥的长度
    mRsaPriLen = RSA_size(mRsaPri);

    // 4.关闭文件
    if (file) fclose(file);
    return true;
}

bool RsaEncDec::InitPriKeyFormString(const char *keyStr) {
    // 1.构造bio
    BIO *bio = NULL;
    if ((bio = BIO_new_mem_buf((void *)keyStr, -1)) == NULL) // 从字符串读取RSA公钥
    {
        return -1;
    }

    // 2.从私钥中获取 加密的秘钥
    if ((mRsaPri = PEM_read_bio_RSAPrivateKey(bio, NULL, NULL, NULL)) == NULL) // 从bio结构中得到rsa结构
    {
        // BIO_set_close(bio, BIO_CLOSE);
        BIO_ctrl(bio, BIO_CTRL_SET_CLOSE, BIO_CLOSE, NULL);
        BIO_free(bio);
        return false;
    }

    // 3.获取秘钥的长度
    mRsaPriLen = RSA_size(mRsaPri);
    // BIO_set_close(bio, BIO_CLOSE);
    BIO_ctrl(bio, BIO_CTRL_SET_CLOSE, BIO_CLOSE, NULL);
    BIO_free(bio);
    return true;
}

int RsaEncDec::DoEncryptWithPriKey(uint8_t *inBuf, int len, uint8_t *out, int maxOutLen) {
    if (!mRsaPri) {
        return -1;
    }

    // 1.RSA_PKCS1_PADDING 填充模式，最常用的模式
    // 要求:
    // 输入：必须 比 RSA 钥模长(modulus) 短至少11个字节, 也就是　RSA_size(rsa) – 11
    // 如果输入的明文过长，必须切割，　然后填充
    // 输出：和modulus一样长
    if ((len > mRsaPriLen - 11) || (maxOutLen < mRsaPriLen)) {
        return -2;
    }

    int outLen = RSA_private_encrypt(len, inBuf, out, mRsaPri, RSA_PKCS1_PADDING);
    return outLen;
}

bool RsaEncDec::InitPubKey(const char *filePath) {
    FILE *file = NULL;

    if ((file = fopen(filePath, "r")) == NULL) {
        return false;
    }

    if ((mRsaPub = PEM_read_RSA_PUBKEY(file, NULL, NULL, NULL)) == NULL) {
        ERR_print_errors_fp(stdout);
        fclose(file);
        return false;
    }

    mRsaPubLen = RSA_size(mRsaPub);

    if (file) fclose(file);
    return true;
}

bool RsaEncDec::InitPubKeyFormString(const char *keyStr) {
    BIO *bio = NULL;
    if ((bio = BIO_new_mem_buf((void *)keyStr, -1)) == NULL) // 从字符串读取RSA公钥
    {
        // BIO_set_close(bio, BIO_CLOSE);
        BIO_ctrl(bio, BIO_CTRL_SET_CLOSE, BIO_CLOSE, NULL);
        BIO_free(bio);
        return false;
    }

    if ((mRsaPub = PEM_read_bio_RSA_PUBKEY(bio, NULL, NULL, NULL)) == NULL) // 从bio结构中得到rsa结构
    {
        // BIO_set_close(bio, BIO_CLOSE);
        BIO_ctrl(bio, BIO_CTRL_SET_CLOSE, BIO_CLOSE, NULL);
        BIO_free(bio);
        return false;
    }

    mRsaPubLen = RSA_size(mRsaPub);
    // BIO_set_close(bio, BIO_CLOSE);
    BIO_ctrl(bio, BIO_CTRL_SET_CLOSE, BIO_CLOSE, NULL);
    BIO_free(bio);
    return true;
}

int RsaEncDec::DoDecryptWithPubKey(uint8_t *inBuf, int len, uint8_t *out, int maxOutLen) {
    if (!mRsaPub) {
        return -1;
    }

    if ((len > mRsaPubLen)) {
        return -2;
    }

    int outLen = RSA_public_decrypt(len, inBuf, out, mRsaPub, RSA_PKCS1_PADDING);
    return outLen;
}

#define RSA_READ_SIZE 117
#define ADDTAG_DEC printf("DecFile %d\n", __LINE__);
bool RsaEncDec::DecFile(const char *pubKey, const char *sourceFile, const char *dstFile) {
    printf("%ld -- DecFile %s %s %s\n", time(NULL), pubKey, sourceFile, dstFile);
    RsaEncDec rsa;
    rsa.InitPubKeyFormString(pubKey);

    std::ifstream fin;
    std::ofstream ofs;
    fin.open(sourceFile, std::ios_base::in | std::ios_base::binary);
    if (fin.fail()) {
        ADDTAG_DEC;
        return false;
    }

    ofs.open(dstFile, std::ios_base::out);
    if (!ofs.is_open()) {
        fin.close();
        ADDTAG_DEC;
        return false;
    }

    char readBuf[2048];
    char getMd5[32];
    // read 129 byte
    fin.read(readBuf, 128);
    int readLen = fin.gcount();
    if (readLen != 128) {
        ADDTAG_DEC;
        return false;
    }

    RsaEncDec rsaDec;
    rsaDec.InitPubKeyFormString(pubKey);
    int outLen = rsaDec.DoDecryptWithPubKey((uint8_t *)readBuf, 128, (uint8_t *)getMd5, sizeof(getMd5));
    if (outLen != 32) {
        fin.close();
        ofs.close();
        ADDTAG_DEC;
        return false;
    }

    while (true) {
        if (!fin.eof()) {
            fin.read(readBuf, sizeof(readBuf));
            readLen = fin.gcount();
            if (readLen > 0) {
                ofs.write(readBuf, readLen);
            }
        } else {
            ADDTAG_DEC;
            break;
        }
    }

    ofs.flush();
    fin.close();
    ofs.close();
    printf("%ld -- DecFile Success!!\n", time(NULL));

    MD5 md5;
    char *destFileMd5 = md5.digestFile((char *)dstFile);
    if (memcmp(getMd5, destFileMd5, 32) == 0) {
        ADDTAG_DEC;
        return true;
    }
    ADDTAG_DEC;
    return false;
}
