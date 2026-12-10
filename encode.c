#include <stdio.h>
#include "encode.h"
#include "types.h"
#include "common.h"
#include<string.h>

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

uint get_file_size(FILE *fptr)
{
    // Find the size of secret file data
    long size;

    if (fseek(fptr, 0, SEEK_END) != 0)
    {
        return 0;
    }

    size = ftell(fptr);

    if (size < 0)
    {
        rewind(fptr);
        return 0;
    }

    rewind(fptr);
    // return secret file size
    return (uint)size;
}


/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(int argc,char *argv[], EncodeInfo *encInfo)
{
    // step 1 -> check argv[2] is having .bmp or not
        //yes -> store the file name into encInfo -> src_image_fname = argv[2]
        //no - > return e_failure

    // step 2 -> check argv[3] is having extn there or not 
        // yes - > store the file name into encInfo -> secret_fname = argv[3]
        // no -> return e_failure
    
    // step 3 -> check argv[4] is NULL or not
        //yes -> check argv[4] is having .bmp or not
                //yes -> store the file name into encInfo -> stego_image_fname = argv[4]
                //no - > return e_failure
        
        //no -> store default name the encInfo -> stego_image_fname = "stego.bmp"

    // return e_success;
    

    // Step 1: Validate source image
    char *extn = strrchr(argv[2], '.');

    if (extn != NULL && strcmp(extn, ".bmp") == 0)
    {
        encInfo->src_image_fname = argv[2];
    }
    else
    {
        return e_failure;
    }

    // Step 2: Validate secret file extension
    extn = strrchr(argv[3], '.');

    if (extn != NULL)
    {
        if (strlen(extn) >= sizeof(encInfo->extn_secret_file))
        {
            return e_failure;
        }

        encInfo->secret_fname = argv[3];
        strcpy(encInfo->extn_secret_file, extn);
    }
    else
    {
        return e_failure;
    }

    // Step 3: Validate optional output image filename
    if (argc==5)
    {
        extn = strrchr(argv[4], '.');

        if (extn != NULL && strcmp(extn, ".bmp") == 0)
        {
            encInfo->stego_image_fname = argv[4];
        }
        else
        {
            return e_failure;
        }
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    if (strcmp(encInfo->src_image_fname,encInfo->stego_image_fname) == 0)
   {
     printf("Error: Source and output image names must be different\n");
     return e_failure;
   }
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
        fclose(encInfo->fptr_src_image);
         encInfo->fptr_src_image = NULL;

        return e_failure;
    }
    encInfo->size_secret_file = get_file_size(encInfo->fptr_secret);
    printf("Secret file size from get_file_size = %lu\n",encInfo->size_secret_file);
    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n", encInfo->stego_image_fname);
        
        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Magic                 = 2 × 8 = 16
    // Extension size        = 4 × 8 = 32
    // Extension             = 4 × 8 = 32
    // Secret size           = 4 × 8 = 32
    // Secret data           = 9 × 8 = 72

    
    //step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encoInfo -> fptr_src_image)
    encInfo -> image_capacity = get_image_size_for_bmp(encInfo -> fptr_src_image);
   //step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)
    encInfo -> size_secret_file = get_file_size(encInfo -> fptr_secret);
    //step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)
                //t -> return e_success;
                //f -> return e_failure
    printf("Image capacity = %u\n", encInfo->image_capacity);
    printf("Secret file size = %ld\n", encInfo->size_secret_file);
    printf("Secret extension = %s\n", encInfo->extn_secret_file);
    printf("Extension length = %zu\n", strlen(encInfo->extn_secret_file));
   if( encInfo -> image_capacity >= 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8))
   {
    return e_success;
   }
   else
   {
    return e_failure;
   }
   
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    
    char buffer[54];// declare one character buffer of size 54

    rewind(fptr_src_image);// step 1 -> rewind source file pointer

    if (fread(buffer, 1, 54, fptr_src_image) != 54) // step 2 -> read 54 bytes from source file fread()

    {
        return e_failure;
    }

    if (fwrite(buffer, 1, 54, fptr_dest_image) != 54)// step 3 -> write 54 bytes to dest file fwrite()
    {
        return e_failure;
    }

    return e_success;// return e_success
}
Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // char buffer[8];
     char buffer[8];
     //repeat this for strlen(magic_string) times from step 1
     for(int i=0;i<strlen(magic_string);i++)
        {
            if(fread(buffer,sizeof(char),8,encInfo->fptr_src_image)!=8)//step 1 -> read 8 bytes from source file

            {
                return e_failure;
            }
           if(encode_byte_to_lsb(magic_string[i],buffer)==e_failure)//step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)
           {
            return e_failure;
           }
           //step 3 -> write the buffer into dest file
           if(fwrite(buffer,sizeof(char),8,encInfo->fptr_stego_image)!=8)
           {
            return e_failure;
           }

           
        }
        return e_success;
}
Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    // char buffer[32];

    char buffer[32];
    if(fread(buffer,sizeof(char),32,encInfo->fptr_src_image)!=32)//step 1 -> read 32 bytes from source file
    {
        return e_failure;
    }
    if(encode_size_to_lsb(size, buffer)==e_failure)//step 2 -> call encode_size_to_lsb(size, buffer)
    {
        return e_failure;
    }
    if(fwrite(buffer,sizeof(char),32,encInfo->fptr_stego_image)!=32)
    //step 3 -> write the buffer into dest file
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    // char buffer[8];
    char buffer[8];

    // repeat this for strlen(file_extn) times from step 1 
    
    for(int i=0;i<strlen(file_extn);i++)
    {
        if(fread(buffer,sizeof(char),8,encInfo->fptr_src_image)!=8)//step 1 -> read 8 bytes from source file

        {
            return e_failure;
        }
        if(encode_byte_to_lsb(file_extn[i],buffer)==e_failure)//step 2 -> call encode_byte_to_lsb(file_extn[i], buffer)
        {
            return e_failure;
        }
        if(fwrite(buffer,sizeof(char),8,encInfo->fptr_stego_image)!=8)//step 3 -> write the buffer into dest file
        {
            return e_failure;
        }
    }
   return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    // char buffer[32];
     char buffer[32];
    if(fread(buffer,sizeof(char),32,encInfo->fptr_src_image)!=32)//step 1 -> read 32 bytes from source file

    {
        return e_failure;
    }
    if (file_size < 0 || (unsigned long)file_size > 0xFFFFFFFFUL) //step 2 -> call encode_size_to_lsb(file_size, buffer)
    {
        return e_failure;
    }

    if(encode_size_to_lsb(file_size,buffer)==e_failure) //step 3 -> write the buffer into dest file
    {
        return e_failure;
    }
    if(fwrite(buffer,sizeof(char),32,encInfo->fptr_stego_image)!=32)
    {
        return e_failure;
    }
    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // Move pointer to beginning of secret file
    // char buffer[8];

    //step 2 -> read 8 bytes from source file
    //step 1 -> read secret data from file and store it into encInfo -> secret_data

    //step 3 -> call encode_byte_to_lsb(encInfo -> secret_data[i], buffer)

    //step 4 -> write the buffer into dest file

    // repeat this for size_secret_file times from step 2
   rewind(encInfo->fptr_secret);
   //fread(encInfo->secret_data,sizeof(char),72,encInfo->fptr_secret);
   char buffer[8];
   char data;
   
   for(int i=0;i<encInfo->size_secret_file;i++)
   {
     // Step 1: Read one byte from secret file
        if (fread(&data, 1, 1, encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }

        // Step 2: Read 8 bytes from source image
        if (fread(buffer, 1, 8, encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        // Step 3: Encode secret byte into image buffer
        if (encode_byte_to_lsb(data, buffer) == e_failure)
        {
            return e_failure;
        }

        // Step 4: Write modified bytes to destination image
        if (fwrite(buffer, sizeof(char), 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
   
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while(fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        if(fwrite(&ch, 1, 1, fptr_dest)!=1)// Write to destination
        {
            return e_failure;
        }       
    }

    /*if(ftell(fptr_src) == ftell(fptr_dest))  // Check if both pointers match
    {
        return e_success;
    }
    return e_failure;*/
    if (ferror(fptr_src))
    {
        return e_failure;
    }

    return e_success;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // Repeat for 8 bits

    // Extract LSB from data

    // Clear LSB of image byte

    // Put data bit into image LSB

    // Shift data right
    
    int mask = 1;
    unsigned char value = (unsigned char)data;

    for (int i = 0; i < 8; i++)
    {
        // Clear the LSB of the image byte
        image_buffer[i] = image_buffer[i] & ~(mask);

        // Extract the data bit and store it in the image LSB
        if ((value >> (7 - i)) & mask)
        {
            image_buffer[i] = image_buffer[i] | mask;
        }
    }

    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    // write logic to encode the int
    int mask = 1;
    unsigned int value = (unsigned int)size;

    for (int i = 0; i < 32; i++)
    {
        // Clear the LSB of the image byte
        imageBuffer[i] = imageBuffer[i] & ~(mask);

        // Extract the size bit and store it in the image LSB
        if ((value >> (31 - i)) & mask)
        {
            imageBuffer[i] = imageBuffer[i] | mask;
        }
    }

    return e_success;
}
Status do_encoding(EncodeInfo *encInfo)
{
    //step 1 -> check open_files(encInfo) is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    //step 2 -> check check_capacity(encInfo) is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    //step 3 -> call copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    //step 4 -> call encode_magic_string(MAGIC_STRING, encInfo)

    //step 5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)

    //step 6 -> call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)

    //step 7 -> call encode_secret_file_size(encInfo ->  size_secret_file, encInfo)

    //step 8 -> call encode_secret_file_data(encInfo)

    //step 9 -> copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success


    // return e_success


    printf("Opening files...\n");
    if (open_files(encInfo) == e_failure)//check open_files(encInfo) is returning e_success or not
    {
        printf("Error: Failed to open files\n");
        close_files(encInfo);
        return e_failure;
    }
    printf("Files opened successfully\n");

    printf("Checking capacity...\n");//check check_capacity(encInfo) is returning e_success or not
    if (check_capacity(encInfo) == e_failure)
    {
        printf("Error: Insufficient capacity\n");
        close_files(encInfo);
        return e_failure;
    }
    printf("Capacity checked successfully\n");

    printf("Copying BMP header...\n");//call copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
    {
        printf("Error: Failed to copy BMP header\n");
        close_files(encInfo);
        return e_failure;
    }
    printf("BMP header copied successfully\n");

    printf("Encoding magic string...\n");//call encode_magic_string(MAGIC_STRING, encInfo)
    if (encode_magic_string(MAGIC_STRING, encInfo) == e_failure)
    {
        printf("Error: Failed to encode magic string\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Encoding secret file extension size...\n");//call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)

    if (encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo) == e_failure)
    {
        printf("Error: Failed to encode extension size\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Encoding secret file extension...\n");//call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)

    if (encode_secret_file_extn(encInfo->extn_secret_file,encInfo) == e_failure)
    {
        printf("Error: Failed to encode extension\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Encoding secret file size...\n");//call encode_secret_file_size(encInfo ->  size_secret_file, encInfo)
    if (encode_secret_file_size(encInfo->size_secret_file,encInfo) == e_failure)
    {
        printf("Error: Failed to encode secret file size\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Encoding secret file data...\n");//call encode_secret_file_data(encInfo)
    if (encode_secret_file_data(encInfo) == e_failure)
    {
        printf("Error: Failed to encode secret file data\n");
        close_files(encInfo);
        return e_failure;
    }

    printf("Copying remaining image data...\n");//copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
    if (copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image) == e_failure)
    {
        printf("Error: Failed to copy remaining image data\n");
        close_files(encInfo);
        return e_failure;
    }
    printf("Remaining image data copied successfully\n");

    close_files(encInfo);

    return e_success;
}
//closing all files
void close_files(EncodeInfo *encInfo)
{
    if (encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }

    if (encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }

    if (encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }
}


    