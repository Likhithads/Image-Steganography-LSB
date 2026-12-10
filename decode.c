
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "decode.h"
#include "common.h"
#include "types.h"

#define BMP_HEADER_SIZE 54

/* Read and validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] == NULL)
    {
        return e_failure;
    }

    if (strstr(argv[2], ".bmp") == NULL)
    {
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
    {
        if (strlen(argv[3]) >= sizeof(decInfo->output_fname))
        {
            return e_failure;
        }

        strcpy(decInfo->output_fname, argv[3]);
    }
    else
    {
        strcpy(decInfo->output_fname, "decoded");
    }

    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output = NULL;
    decInfo->extn_size = 0;
    decInfo->extn_secret_file[0] = '\0';
    decInfo->size_secret_file = 0;

    return e_success;
}

// Open the encoded BMP image 
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    return e_success;
}

//Decode one byte from 8 image bytes 
unsigned char decode_byte_from_lsb(char *image_buffer)
{
    unsigned char data = 0;

    for (int i = 0; i < 8; i++)
    {
        data = data << 1;
        data = data | ((unsigned char)image_buffer[i] & 1);
    }

    return data;
}

//Decode an integer from 32 image bytes 
int decode_size_from_lsb(char *image_buffer)
{
    unsigned int size = 0;

    for (int i = 0; i < 32; i++)
    {
        size = size << 1;
        size = size | ((unsigned char)image_buffer[i] & 1);
    }

    return (int)size;
}

//Decode and verify the magic string 
Status decode_magic_string(DecodeInfo *decInfo)
{
    char buffer[8];
    char magic[sizeof(MAGIC_STRING)] = {0};

    for (int i = 0; i < (int)strlen(MAGIC_STRING); i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        magic[i] = decode_byte_from_lsb(buffer);
    }

    magic[strlen(MAGIC_STRING)] = '\0';

    if (strcmp(magic, MAGIC_STRING) == 0)
    {
        return e_success;
    }

    return e_failure;
}

// Decode the length of the secret file extension 
Status decode_secret_file_extn_size(DecodeInfo *decInfo)
{
    char buffer[32];

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    decInfo->extn_size = decode_size_from_lsb(buffer);

    if (decInfo->extn_size <= 0 ||
        decInfo->extn_size >= sizeof(decInfo->extn_secret_file))
    {
        return e_failure;
    }

    return e_success;
}

// Decode the extension, for example .txt 
Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    char buffer[8];

    for (int i = 0; i < decInfo->extn_size; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        decInfo->extn_secret_file[i] =
            decode_byte_from_lsb(buffer);
    }

    decInfo->extn_secret_file[decInfo->extn_size] = '\0';

    return e_success;
}

// Decode the size of the secret file 
Status decode_secret_file_size(DecodeInfo *decInfo)
{
    char buffer[32];

    if (fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    decInfo->size_secret_file = decode_size_from_lsb(buffer);

    if (decInfo->size_secret_file < 0)
    {
        return e_failure;
    }

    return e_success;
}

// Extract the secret file data 
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char buffer[8];
    unsigned char data;

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("fopen");
        return e_failure;
    }

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(buffer, 1, 8, decInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }

        data = decode_byte_from_lsb(buffer);

        if (fwrite(&data, 1, 1, decInfo->fptr_output) != 1)
        {
            return e_failure;
        }
    }

    return e_success;
}

// Perform all decoding steps in order 
Status do_decoding(DecodeInfo *decInfo)
{
    if (open_decode_files(decInfo) == e_failure)
    {
        return e_failure;
    }

    //Skip the 54-byte BMP header 
    if (fseek(decInfo->fptr_stego_image,
              BMP_HEADER_SIZE, SEEK_SET) != 0)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    if (decode_magic_string(decInfo) == e_failure)
    {
        printf("Error: Magic string does not match\n");
        close_decode_files(decInfo);
        return e_failure;
    }

    if (decode_secret_file_extn_size(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    if (decode_secret_file_extn(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    // Add the original extension to the default filename 
    if (strcmp(decInfo->output_fname, "decoded") == 0)
    {
        if (strlen(decInfo->output_fname) +
            strlen(decInfo->extn_secret_file) >=
            sizeof(decInfo->output_fname))
        {
            close_decode_files(decInfo);
            return e_failure;
        }

        strcat(decInfo->output_fname, decInfo->extn_secret_file);
    }

    if (decode_secret_file_size(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    if (decode_secret_file_data(decInfo) == e_failure)
    {
        close_decode_files(decInfo);
        return e_failure;
    }

    close_decode_files(decInfo);

    printf("Decoding completed successfully\n");

    return e_success;
}

//Close opened files 
void close_decode_files(DecodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }
}
