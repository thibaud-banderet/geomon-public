/***********************************************************************************
Author 	    :     Demierre Michel and Fabrice Steffen 			        		
Date	      :     10.09.2010	
Filename    :     vector.h	

uC          :     MSP430 family
C compiler  :     IAR Embedded Workbench

Object      :     3d structures for calculations

Project     :     -

Copyright   :
************************************************************************************/

#ifndef __VECTOR_H__
#define __VECTOR_H__

#include <stdint.h>


typedef struct {    // 6X 32 bits
  int32_t xq;        // Real part
  int32_t yq;
  int32_t zq;
  int32_t xi;        // Imaginary part
  int32_t yi;
  int32_t zi;
} vector_qi_t;


typedef struct {  // 3X 16 bits
  int16_t x;
  int16_t y;
  int16_t z;
} vector16_t;


typedef struct {  // 3X 32 bits
  int32_t x;
  int32_t y;
  int32_t z;
} vector32_t;


#endif // __VECTOR_H__