
//#include <inttypes.h>
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __AES_128_H
#define __AES_128_H

#include <inttypes.h>
#if defined (__cplusplus)
extern "C" {
#endif

//#define uint32_t unsigned int
/* Includes ------------------------------------------------------------------*/

/*********************- AES ALGORITHM VERSION -*********************************
Used to select the AES algorithm version to use.
  - CRL_AES_ALGORITHM=1, version with 522 bytes of look-up tables, slower than version 2.
  - CRL_AES_ALGORITHM=2, version with 2048 bytes of look-up tables, faster than version 1.*/
#define CRL_AES_ALGORITHM	2

/* Exported types ------------------------------------------------------------*/
/* Exported constants --------------------------------------------------------*/
#define AES_BLOCK_SIZE  4  /* Number of 32 bit words to store an AES128 block. */
#define AES_KEY_SIZE    4  /* Number of 32 bit words to store an AES128 key. */
#define AES_EXPKEY_SIZE 44 /* Number of 32bits words to store in an AES128 expanded key. */
                           /* The expanded key is the key after the keyschedule. */

/* Exported macro ------------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

/* According to key computes the expanded key exp for AES128 encryption. */
void AES_keyschedule_enc(uint32_t* key, uint32_t* exp);
/* According to key computes the expanded key exp for AES128 decryption. */
void AES_keyschedule_dec(uint32_t* key, uint32_t* exp);

/* Encrypts, according to the expanded key expkey, one block of 16 bytes 
   at address 'input_pointer' into the block at address 'output_pointer'.
   They can be the same. */
void AES_encrypt(uint32_t* input_pointer, uint32_t* output_pointer, uint32_t* expkey);

/* Decrypts, according to the expanded key expkey, one block of 16 bytes 
   at address 'input_pointer' into the block at address 'output_pointer'.
   They can be the same.*/
void AES_decrypt(uint32_t* input_pointer, uint32_t* output_pointer, uint32_t* expkey);

#if defined (__cplusplus)
}
#endif

#endif /* __AES_128_H */
