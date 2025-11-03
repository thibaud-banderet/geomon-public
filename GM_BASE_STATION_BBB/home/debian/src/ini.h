/* ini.h -- simple .INI file parser

inih is released under the New BSD license (see LICENSE.txt). Go to the project
home page for more info:

http://code.google.com/p/inih/

 Version ini.h_r29


 LFE modified to use getline to avoid 200 characters line limitations which lead to bad file interpretation.
*/

#ifndef __INI_H__
#define __INI_H__


/**
 * Parses a given INI-style file which may have [section]s, name = value pairs
 * (whitespace stripped), and comments starting with ';'
 * 
 * Section is "" if name = value pair parsed before any section heading, name:value
 * pairs are also supported as a concession to Python's ConfigParser
 * 
 * For each name = value pair parsed, calls handler function with given user
 * pointer as well as section, name, and value (data only valid for duration
 * of handler call)
 * 
 * Handler should return nonzero on success, zero on error
 * @param file file to parse
 * @param handler the handler to call once a parameter is found
 * @param user error file to write errors in
 * @return 0 on success, otherwise an error code
 */ 
int ini_parse(const char* filename,
              int (*handler)(void* user, const char* section,
                             const char* name, const char* value),
              void* user);


// Nonzero to allow multi-line value parsing, in the style of Python's ConfigParser
// If allowed, ini_parse() will call the handler with the same name for each subsequent line parsed
#ifndef INI_ALLOW_MULTILINE
#define INI_ALLOW_MULTILINE 0
#endif


// Nonzero to allow a UTF-8 BOM sequence (0xEF 0xBB 0xBF) at the start of the file
// See http://code.google.com/p/inih/issues/detail?id=21
#ifndef INI_ALLOW_BOM
#define INI_ALLOW_BOM 1
#endif


// Stop parsing on first error (default is to keep parsing)
#ifndef INI_STOP_ON_FIRST_ERROR
#define INI_STOP_ON_FIRST_ERROR 1
#endif


#endif // __INI_H__
