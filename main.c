/*
Name:Likitha D S
Batch:26018C
Date:29/10/2026
Project Name:Steganography
*/
#include <stdio.h>
#include "encode.h"
#include "types.h"
#include<string.h>
#include "decode.h"

OperationType check_operation_type(char *);


int main(int argc, char *argv[])
{
    //step 1 -> check check_operation_type(argv[1]) is returning e_encode or not
        // yes -> EncodeInfo encInfo;
            // check read_and_validate_encode_args(argv, &encInfo) is returning e_success or e_failure
                // failure -> print error msg and stop
                // success -> print success msg 
                            // check do_encoding(&encInfo) is returning e_success or e_failure
                                    // failure -> print error msg and stop
                                    // success -> print success msg and stop

    if (argc < 2)
    {
        printf("Enter valid arguments\n");
        return 1;
    }

    if (check_operation_type(argv[1]) == e_encode)
    {
        if (argc < 4)
        {
            printf("Enter valid arguments\n");
            return 1;
        }

        EncodeInfo encInfo;

        if (read_and_validate_encode_args(argc, argv, &encInfo) == e_success)
        {
            printf("Validated successfully\n");
        }
        else
        {
            printf("Enter valid arguments\n");
            return 1;
        }

        if (do_encoding(&encInfo) == e_success)
        {
            printf("Encoding done successfully\n");
        }
        else
        {
            printf("Encoding failed\n");
            return 1;
        }
    }
    else if (check_operation_type(argv[1]) == e_decode)
    {
        if (argc < 3)
        {
            printf("Enter valid arguments\n");
            return 1;
        }

        DecodeInfo decInfo;

        if (read_and_validate_decode_args(argv, &decInfo) == e_success)
        {
            printf("Decode arguments validated successfully\n");
        }
        else
        {
            printf("Enter valid arguments\n");
            return 1;
        }

        if (do_decoding(&decInfo) == e_success)
        {
            printf("Decoding done successfully\n");
        }
        else
        {
            printf("Decoding failed\n");
            return 1;
        }
    }
    else
    {
        printf("Enter valid arguments\n");
        return 1;
    }

    return 0;

      
    
}
OperationType check_operation_type(char *symbol)
{
    //step 1 -> check symbol is -e or not
        // yes -> return e_encode
    
    if(strcmp(symbol,"-e")==0)
    {
        return e_encode;
    }
    // step 2 -> check symbol is -d or not
        // yes -> return e_decode
    else if(strcmp(symbol,"-d")==0)
    {
        return e_decode;
    }
    
    // return e_unsupported
    else
    {
        return e_unsupported;
    }
    
}
