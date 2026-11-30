#include <nss.h>
#include <pk11pub.h>
#include <ssl.h>
#include <sslproto.h>

#include <stdio.h>
#include <string.h>

static int test_aes_gcm(void)
{
    static const unsigned char expected[] = {
        0x03, 0x88, 0xda, 0xce, 0x60, 0xb6, 0xa3, 0x92,
        0xf3, 0x28, 0xc2, 0xb9, 0x71, 0xb2, 0xfe, 0x78,
        0xab, 0x6e, 0x47, 0xd4, 0x2c, 0xec, 0x13, 0xbd,
        0xf5, 0x3a, 0x67, 0xb2, 0x12, 0x57, 0xbd, 0xdf,
    };
    unsigned char key_bytes[16] = {0};
    unsigned char iv[12] = {0};
    unsigned char plain[16] = {0};
    CK_GCM_PARAMS_V3 gcm = {
        .pIv = iv,
        .ulIvLen = sizeof iv,
        .ulIvBits = sizeof iv * 8,
        .ulTagBits = 128,
    };
    SECItem parameters = {siBuffer, (unsigned char*)&gcm, sizeof gcm};
    SECItem key_data = {siBuffer, key_bytes, sizeof key_bytes};
    PK11SlotInfo* slot = PK11_GetInternalSlot();
    if (!slot)
        return 0;
    PK11SymKey* key = PK11_ImportSymKey(slot, CKM_AES_GCM, PK11_OriginUnwrap,
                                       CKA_ENCRYPT, &key_data, NULL);
    PK11_FreeSlot(slot);
    if (!key)
        return 0;

    unsigned char encrypted[sizeof expected];
    unsigned int size;
    int passed = PK11_Encrypt(key, CKM_AES_GCM, &parameters,
                              encrypted, &size, sizeof encrypted, plain, sizeof plain) == SECSuccess
        && size == sizeof encrypted && memcmp(expected, encrypted, size) == 0;
    unsigned char decrypted[sizeof plain];
    passed = passed
        && PK11_Decrypt(key, CKM_AES_GCM, &parameters,
                        decrypted, &size, sizeof decrypted, encrypted, sizeof encrypted) == SECSuccess
        && size == sizeof decrypted && memcmp(plain, decrypted, size) == 0;
    PK11_FreeSymKey(key);
    return passed;
}

int main(void)
{
    static const unsigned char expected[] = {
        0xba, 0x78, 0x16, 0xbf, 0x8f, 0x01, 0xcf, 0xea,
        0x41, 0x41, 0x40, 0xde, 0x5d, 0xae, 0x22, 0x23,
        0xb0, 0x03, 0x61, 0xa3, 0x96, 0x17, 0x7a, 0x9c,
        0xb4, 0x10, 0xff, 0x61, 0xf2, 0x00, 0x15, 0xad,
    };
    if (NSS_NoDB_Init(NULL) != SECSuccess) {
        fprintf(stderr, "NSS_NoDB_Init failed with NSPR error %d\n", PR_GetError());
        return 1;
    }
    unsigned char digest[sizeof expected];
    SSLVersionRange range;
    const int hash_ok =
        PK11_HashBuf(SEC_OID_SHA256, digest, (const unsigned char*)"abc", 3) == SECSuccess
        && memcmp(digest, expected, sizeof expected) == 0;
    const int aes_ok = test_aes_gcm();
    const int tls_ok = SSL_VersionRangeGetSupported(ssl_variant_stream, &range) == SECSuccess
        && range.max >= SSL_LIBRARY_VERSION_TLS_1_3;
    const int shutdown_ok = NSS_Shutdown() == SECSuccess;
    printf("NSS SHA-256=%s AES-GCM=%s TLS-1.3=%s shutdown=%s\n",
           hash_ok ? "pass" : "fail", aes_ok ? "pass" : "fail",
           tls_ok ? "pass" : "fail", shutdown_ok ? "pass" : "fail");
    return hash_ok && aes_ok && tls_ok && shutdown_ok ? 0 : 2;
}
