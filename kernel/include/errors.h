/* kernal/errors.h — kernel-wide error codes */
#ifndef KERNAL_ERRORS_H
#define KERNAL_ERRORS_H

typedef enum {
    KERN_OK              =  0,
    KERN_ERR_NO_MEMORY   = -1,
    KERN_ERR_BAD_ARG     = -2,
    KERN_ERR_NOT_FOUND   = -3,
    KERN_ERR_EXISTS      = -4,
    KERN_ERR_NO_PROCESS  = -5,
    KERN_ERR_FULL        = -6,
    KERN_ERR_IO          = -7,
} kerror;

#endif /* KERNAL_ERRORS_H */