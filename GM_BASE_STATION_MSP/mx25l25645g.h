
#ifndef    __MX25L25645G_H__
#define    __MX25L25645G_H__


#include <stdint.h>


//Mode setting commands
#define MX25_ENABLE_4_BYTE       0xB7    //EN4B (Enter 4-byte Mode)

#define MX25_FLASH_SIZE_BYTES 33554432  // 32MB
#define MX25_PAGE_SIZE 256


/**
 * Reads len bytes from address addr and writes to buf
 * The read instruction supports up to 50MHz read
 * @param buf buffer to receive data
 * @param addr valid address in range 0x0 - 0x01FFFFFF
 * @param len number of bytes to read
 */
void mx25_read(uint8_t* buf, uint32_t addr, uint16_t len);


/**
 * Clears all bits in the device to 0xff
 * WARNING : This operation takes ~90s to complete
 * This function returns after sending the command
 * Not after the operation completes
 */
void mx25_chip_erase(void);


/**
 * Clears SRWD, QE, BP3, BP2, BP1 and BP0
 */
void mx25_clear_write_protection(void);


/**
 * Enables 4-byte addressing, allowing to access
 * all of the memory
 */
void mx25_enable_4_byte_address(void);


/**
 * Writes len data from buffer at addr
 * Internally this uses page-programming with pages
 * of 256 bytes
 * @param buf buffer with the data to write
 * @param addr address to write to
 * @param len how many bytes to write
 */
void mx25_write(const uint8_t* buf, uint32_t addr, uint16_t len);

#endif    /* __MX25L25645G_H__ */
