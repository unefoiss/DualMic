// One-shot Windows setup helper. Run only in a newly created per-user folder.
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <psa/crypto.h>
#include <mbedtls/ctr_drbg.h>
#include <mbedtls/entropy.h>
#include <mbedtls/x509_crt.h>
#include <mbedtls/platform_util.h>
#define CHECK(expr) do { if ((rc = (expr)) != 0) goto finish; } while(0)
static int save(const char *path, const unsigned char *pem) {
    HANDLE h=CreateFileA(path,GENERIC_WRITE,0,NULL,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,NULL);
    if(h==INVALID_HANDLE_VALUE)return -1;
    DWORD n=0,size=(DWORD)strlen((const char*)pem);
    int ok=WriteFile(h,pem,size,&n,NULL)&&n==size;
    CloseHandle(h);
    return ok?0:-1;
}
static int issue(int mac,mbedtls_ctr_drbg_context *rng) {
    int rc=0;
    unsigned char buf[4096]={0},serial[16];
    char *host=mac?"receiver.local":"sender.local";
    char cn[48];snprintf(cn,sizeof cn,"CN=%s",host);
    mbedtls_pk_context key;
    mbedtls_x509write_cert crt;
    mbedtls_pk_init(&key);mbedtls_x509write_crt_init(&crt);
    CHECK(mbedtls_pk_setup(&key,mbedtls_pk_info_from_type(MBEDTLS_PK_ECKEY)));
    CHECK(mbedtls_ecp_gen_key(MBEDTLS_ECP_DP_SECP256R1,mbedtls_pk_ec(key),mbedtls_ctr_drbg_random,rng));
    CHECK(mbedtls_ctr_drbg_random(rng,serial,sizeof serial));
    serial[0]=(serial[0]&0x7f)|1;
    mbedtls_x509write_crt_set_md_alg(&crt,MBEDTLS_MD_SHA256);
    mbedtls_x509write_crt_set_subject_key(&crt,&key);
    mbedtls_x509write_crt_set_issuer_key(&crt,&key);
    CHECK(mbedtls_x509write_crt_set_subject_name(&crt,cn));
    CHECK(mbedtls_x509write_crt_set_issuer_name(&crt,cn));
    CHECK(mbedtls_x509write_crt_set_serial_raw(&crt,serial,sizeof serial));
    CHECK(mbedtls_x509write_crt_set_validity(&crt,"20260101000000","20460101000000"));
    CHECK(mbedtls_x509write_crt_set_key_usage(&crt,MBEDTLS_X509_KU_DIGITAL_SIGNATURE));
    mbedtls_x509_san_list san={0};
    san.node.type=MBEDTLS_X509_SAN_DNS_NAME;
    san.node.san.unstructured_name.p=(unsigned char*)host;
    san.node.san.unstructured_name.len=strlen(host);
    CHECK(mbedtls_x509write_crt_set_subject_alternative_name(&crt,&san));
    CHECK(mbedtls_x509write_crt_pem(&crt,buf,sizeof buf,mbedtls_ctr_drbg_random,rng));
    CHECK(save(mac?"Mac-Pair\\me.crt":"me.crt",buf));
    CHECK(save(mac?"peer.crt":"Mac-Pair\\peer.crt",buf));
    CHECK(mbedtls_pk_write_key_pem(&key,buf,sizeof buf));
    CHECK(save(mac?"Mac-Pair\\me.key":"me.key",buf));
finish:
    mbedtls_platform_zeroize(buf,sizeof buf);
    mbedtls_x509write_crt_free(&crt);mbedtls_pk_free(&key);
    return rc;
}
int main(void) {
    if(!CreateDirectoryW(L"Mac-Pair",NULL))return 2;
    mbedtls_ctr_drbg_context rng;mbedtls_entropy_context entropy;
    mbedtls_entropy_init(&entropy);mbedtls_ctr_drbg_init(&rng);
    int rc=0;
    CHECK(psa_crypto_init());
    CHECK(mbedtls_ctr_drbg_seed(&rng,mbedtls_entropy_func,&entropy,(const unsigned char*)"DualMic-pair",12));
    CHECK(issue(0,&rng));CHECK(issue(1,&rng));
finish:
    mbedtls_ctr_drbg_free(&rng);mbedtls_entropy_free(&entropy);
    if(rc)fprintf(stderr,"Local pairing failed (%d).\n",rc);
    return rc?1:0;
}
