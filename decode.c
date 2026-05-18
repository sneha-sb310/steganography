#include <stdio.h>
#include "decode.h"
#include "types.h"
#include "common.h"
#include <string.h>

/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_decode_files(DecodeInfo *decInfo)
{
    // Src Image file
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "rb");
    // Do Error handling
    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", decInfo->stego_image_fname);

        return e_failure;
    }
    // No failure return e_success
    return e_success;
}

Status read_and_validate_decode_args(int argc, char *argv[], DecodeInfo *decInfo) // read args from terminal and validate them
{
    if (argc < 3 || argc > 4)
    {
        printf("Invalid Number Of Arguments...!\n");
        return e_failure;
    }

    char *ch = strrchr(argv[2], '.');
    if (ch != NULL && !(strcmp(ch, ".bmp")))
        decInfo->stego_image_fname = argv[2];
    else
        return e_failure;

    if (argc == 3)
        strcpy(decInfo->secret_fname, "output");
    else
    {
        char *ch2 = strrchr(argv[3], '.');
        if (ch2 != NULL)
            strcpy(decInfo->secret_fname, argv[3]);
        else
        {
            printf("Secret file is wrong\n");
            return e_failure;
        }
    }
    return e_success;
}

Status skip_bmp_header(FILE *fptr_stego_image)  //skip 54 bytes from msb as we don't have any data hidden there
{
    printf("Skipping Image header...\n");
    fseek(fptr_stego_image, 54, SEEK_SET);
    return e_success;
}

Status decode_magic_string(DecodeInfo *decInfo) // decoding magic string from image
{
    printf("Decoding Magic String...\n");
    char magic[3];
    magic[2] = '\0';

    decode_image_to_data(magic, 2, decInfo->fptr_stego_image);

    if (strcmp(magic, MAGIC_STRING) != 0)
    {
        printf("Magic string mismatch\n");
        return e_failure;
    }
    return e_success;
}
char decode_lsb_to_byte(char *image_buffer) //decoding each byte from lsb of the image
{
    int size = 8;
    char res = 0x00;
    for (int i = 0; i < size; i++)
    {
        char temp = image_buffer[i] & 1;
        temp = (temp << (size - i - 1));
        res = res | temp;
    }
    return res;
}
Status decode_image_to_data(char *data, int size, FILE *fptr_stego_image)//decode image to get data
{
    // need perticular buffer to store the data
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(image_buffer, 1, 8, fptr_stego_image);
        data[i] = decode_lsb_to_byte(image_buffer);
    }
    return e_success;
}
int decode_lsb_to_size(FILE *fptr_stego_image)
{
    // printf("Encoding File Extension...\n");
    char image_buffer[32];
    int size = 0;
    fread(image_buffer, 1, 32, fptr_stego_image);
    for (int i = 0; i < 32; i++)
    {
        size = size << 1;
        size |= (image_buffer[i] & 1);
    }
    return size;
}
Status decode_extn_size(DecodeInfo *decInfo)
{
    printf("Decoding Secret File Extension...\n");
    decInfo->extn_size = decode_lsb_to_size(decInfo->fptr_stego_image);
    return e_success;
}
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    printf("Decoding Secret File Extension...\n");
    char extn[decInfo->extn_size + 1];
    extn[decInfo->extn_size] = '\0';

    decode_image_to_data(extn, decInfo->extn_size, decInfo->fptr_stego_image);

    strcpy(decInfo->extn_secret_file, extn);
    return e_success;
}
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    printf("Decoding Secret File Size...\n");
    decInfo->size_secret_file = decode_lsb_to_size(decInfo->fptr_stego_image);
    return e_success;
}
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    printf("Decoding Secret File Data...\n");
    char buffer[decInfo->size_secret_file];

    decode_image_to_data(buffer, decInfo->size_secret_file, decInfo->fptr_stego_image);

    decInfo->fptr_secret = fopen(decInfo->secret_fname, "wb");
    if (decInfo->fptr_secret == NULL)
        return e_failure;

    fwrite(buffer, 1, decInfo->size_secret_file, decInfo->fptr_secret);
    fclose(decInfo->fptr_secret);
    return e_success;
}

Status do_decoding(DecodeInfo *decInfo) //call all the funtion to execute decoding
{
    if (open_decode_files(decInfo) == e_failure)
        return e_failure;

    // char *extn = strrchr(decInfo->secret_fname, '.');

    skip_bmp_header(decInfo->fptr_stego_image);

    if (decode_magic_string(decInfo) == e_failure)
        return e_failure;

    decode_extn_size(decInfo);
    decode_secret_file_extn(decInfo);

    strcat(decInfo->secret_fname, decInfo->extn_secret_file);

    decode_secret_file_size(decInfo);
    decode_secret_file_data(decInfo);

    return e_success;
}