/*
Sneha Bujurke
22-12-2025
Steganography is hiding secret data in image.
*/

#include <stdio.h>
#include "encode.h"
#include "decode.h"

#include "types.h"

#include <string.h>

OperationType check_operation_type(char *argv[])    //to check whether we need to do encoding or decoding
{
    if (!(strcmp(argv[1], "-e")))
        return e_encode;
    else if (!(strcmp(argv[1], "-d")))
        return e_decode;
    else
        return e_unsupported;
}
int main(int argc, char *argv[])
{
    if (argc < 2)
    {
        printf("Invalid number of arguments\n");
        return e_failure;
    }

    EncodeInfo encInfo;
    DecodeInfo decInfo;
    int res = check_operation_type(argv);
    if (res == e_encode)
    {
        if (read_and_validate_encode_args(argc, argv, &encInfo) == e_success)
        {
            if (do_encoding(&encInfo) == e_success)
                printf("Successfully Encoded...!\n");
            else
                printf("Encoding Failed...!");
        }
        else
        {
            printf("Invalid Encode Arguments..\n");
            return e_failure;
        }
    }
    else if (res == e_decode)
    {
        if (read_and_validate_decode_args(argc, argv, &decInfo) == e_success)
        {
            if (do_decoding(&decInfo) == e_success)
                printf("Successfully Decoded...!\n");
            else
                printf("Decoding Failed...!");
        }
        else
        {
            printf("Invalid Decode Arguments..\n");
            return e_failure;
        }
    }

    else
    {
        printf("Failed...!");
        return e_failure;
    }
    return e_success;
}