#include <stdio.h>
#include "encode.h"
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
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET);

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image);
    printf("width = %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->secret_fname);

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status read_and_validate_encode_args(int argc, char *argv[], EncodeInfo *encInfo)   //read args from terminal and validate them
{
    if (argc < 4 || argc > 5)
    {
        printf("Invalid Number Of Arguments...!\n");
        return e_failure;
    }

    char *ch = strrchr(argv[2], '.');
    if (ch != NULL && !(strcmp(ch, ".bmp")))
        encInfo->src_image_fname = argv[2];
    else
        return e_failure;

    char *ch1 = strchr(argv[3], '.');
    if (ch1 != NULL)
        encInfo->secret_fname = argv[3];
    else
    {
        printf("Secret file must contain an extension\n");
        return e_failure;
    }

    if (argc == 4)
        encInfo->stego_image_fname = "output.bmp";
    else
    {
        char *ch2 = strrchr(argv[4], '.');
        if (ch2 != NULL && !(strcmp(ch2, ".bmp")))
            encInfo->stego_image_fname = argv[4];
        else
        {
            printf("Stego image must be .bmp file\n");
            return e_failure;
        }
    }
    return e_success;
}
uint get_file_size(FILE *fptr)  //to calculate the size of file
{
    printf("Getting File Size...\n");
    // fseek and ftell
    fseek(fptr, 0, SEEK_END);
    uint size = ftell(fptr);
    fseek(fptr, 0, SEEK_SET);
    return size;
}
Status check_capacity(EncodeInfo *encInfo)  //to check capacity of the image
{
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);

    char *extn = strchr(encInfo->secret_fname, '.');

    uint required_size = (strlen(MAGIC_STRING) * 8) + 32 + (strlen(extn) * 8) + 32 + (encInfo->size_secret_file * 8);
    if (encInfo->image_capacity >= required_size)
        return e_success;
    else
        return e_failure;
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image) //copying 54 bytes from msb to destination file
{
    printf("Copying Image header...\n");
    char buffer[54];
    fseek(fptr_src_image, 0, SEEK_SET);
    fread(buffer, 1, 54, fptr_src_image);
    fwrite(buffer, 1, 54, fptr_dest_image);
    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)   //hiding magic string in image
{
    printf("Encoding Magic String...\n");
    encode_data_to_image((char *)magic_string, strlen(magic_string), encInfo->fptr_src_image, encInfo->fptr_stego_image);
    return e_success;
}
Status encode_byte_to_lsb(char data, char *image_buffer)    //storing each byte in lsb of the image
{
    int size1 = 8;
    for (int i = 0; i < 8; i++)
    {
        char temp = (data >> (size1 - i - 1)) & 1;
        image_buffer[i] = (image_buffer[i] & ~1) | temp;
    }
    return e_success;
}
Status encode_data_to_image(const char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)   //hide all the data in image
{
    char image_buffer[8];
    for (int i = 0; i < size; i++)
    {
        fread(image_buffer, 1, 8, fptr_src_image);
        encode_byte_to_lsb(data[i], image_buffer);
        fwrite(image_buffer, 1, 8, fptr_stego_image);
    }
    return e_success;
}
Status encode_extn_size(int extn_size, EncodeInfo *encInfo)
{
    // printf("Encoding File Extension...\n");
    char image_buffer[32];
    fread(image_buffer, 1, 32, encInfo->fptr_src_image);
    for (int i = 0; i < 32; i++)
    {
        char temp = (extn_size >> (32 - i - 1)) & 1;
        image_buffer[i] = (image_buffer[i] & ~1) | temp;
    }
    fwrite(image_buffer, 1, 32, encInfo->fptr_stego_image);
    return e_success;
}
Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    printf("Encoding Secret File Extension...\n");
    encode_data_to_image(file_extn, strlen(file_extn), encInfo->fptr_src_image, encInfo->fptr_stego_image);
    return e_success;
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    printf("Encoding Secret File Size...\n");
    encode_extn_size(file_size, encInfo);
    return e_success;
}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    printf("Encoding Secret File Data...\n");
    long file_size = get_file_size(encInfo->fptr_secret);
    char data[file_size];

    rewind(encInfo->fptr_secret);

    fread(data, 1, file_size, encInfo->fptr_secret);

    encode_data_to_image(data, strlen(data), encInfo->fptr_src_image, encInfo->fptr_stego_image);
    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest) //copy the remaining image data
{
    printf("Copying Remaining Data...\n");
    char buffer[1];
    while (fread(buffer, 1, 1, fptr_src))
    {
        fwrite(buffer, 1, 1, fptr_dest);
    }
    return e_success;
}
Status do_encoding(EncodeInfo *encInfo) //call all the funtion to execute encoding
{
    if (open_files(encInfo) == e_failure)
        return e_failure;

    if (check_capacity(encInfo) == e_failure)
        return e_failure;

    char *extn = strrchr(encInfo->secret_fname, '.');

    copy_bmp_header(encInfo->fptr_src_image, encInfo->fptr_stego_image);
    encode_magic_string(MAGIC_STRING, encInfo);

    encode_extn_size(strlen(extn), encInfo);
    encode_secret_file_extn(extn, encInfo);
    encode_secret_file_size(encInfo->size_secret_file, encInfo);
    encode_secret_file_data(encInfo);
    copy_remaining_img_data(encInfo->fptr_src_image, encInfo->fptr_stego_image);

    return e_success;
}