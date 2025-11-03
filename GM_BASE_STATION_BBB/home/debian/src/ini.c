/* 
inih (INI Not Invented Here) -- simple .INI file parser

inih is released under the New BSD license (see LICENSE.txt). Go to the project
home page for more info:

http://code.google.com/p/inih/

Version inih_r29 MODIFIED FOR THIS PROJECT
*/

#include "ini.h"

#include "util.h"

#include <ctype.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define MAX_SECTION 50
#define MAX_NAME 50


// Strips whitespace chars off end of given string, in place
static char* rstrip(char* s)
{
  char* p = s + strlen(s);
  while (p > s && isspace((unsigned char)(*--p)))
    *p = '\0';
  return s;
}


// Returns pointer to first non-whitespace char in given string
static char* lskip(const char* s)
{
  while (*s && isspace((unsigned char)(*s)))
    s++;
  return (char*)s;
}


// Returns pointer to first char c or ';' comment in given string
// or pointer to NULL at end of string if neither found
// ';' must be prefixed by a whitespace character to register as a comment
static char* find_char_or_comment(const char* s, char c)
{
  int wasWhitespace = 0;
  while (*s && *s != c && !(wasWhitespace && *s == ';')) {
    wasWhitespace = isspace((unsigned char)(*s));
    s++;
  }
  return (char*)s;
}


// Version of strncpy that ensures dest (size bytes) is null-terminated
static char* strncpy0(char* dest, const char* src, size_t size)
{
  strncpy(dest, src, size);
  dest[size - 1] = '\0';
  return dest;
}


static int ini_parse_file(FILE* file,
                   int (*handler)(void*, const char*, const char*,
                                  const char*),
                   void* user)
{
  char* line = NULL;
  size_t len = 0;
  char section[MAX_SECTION] = "";
  char prevName[MAX_NAME] = "";

  char* start;
  char* end;
  char* name;
  char* value;
  int lineno = 0;
  int error = 0;

  // Scan through file line by line
  while (getline(&line, &len, file) != -1) {
    lineno++;

    start = line;
#if INI_ALLOW_BOM
    if (lineno == 1 && 
        (unsigned char)start[0] == 0xEF &&
        (unsigned char)start[1] == 0xBB &&
        (unsigned char)start[2] == 0xBF) {
      start += 3;
    }
#endif
    start = lskip(rstrip(start));
    if (*start == ';' || *start == '#') {
      // Per Python ConfigParser, allow '#' comments at start of line
    }
#if INI_ALLOW_MULTILINE
    else if (*prevName && *start && start > line) {
      // Non-black line with leading whitespace, treat as continuation
      // of previous name's value (as per Python ConfigParser)
      if (!handler(user, section, prevName, start) && !error) {
        error = lineno;
      }
    }
#endif
    else if (*start == '[') {
      // A "[section]" line
      end = find_char_or_comment(start + 1, ']');
      if (*end == ']') {
        *end = '\0';
        strncpy0(section, start + 1, sizeof(section));
        *prevName = '\0';
      }
      else if (!error) {
        // No ']' found on section line 
        error = lineno;
      }
    }
    else if (*start && *start != ';') {
      // Not a comment, must be a name[=:]value pair
      end = find_char_or_comment(start, '=');
      if (*end != '=') {
        end = find_char_or_comment(start, ':');
      }
      if (*end == '=' || *end == ':') {
        *end = '\0';
        name = rstrip(start);
        value = lskip(end + 1);
        end = find_char_or_comment(value, '\0');
        if (*end == ';') {
          *end = '\0';
        }
        rstrip(value);

        // Valid name[=:]value pair found, call handler
        strncpy0(prevName, name, sizeof(prevName));
        if (!handler(user, section, name, value) && !error) {
          error = lineno;
        }
      }
      else if (!error) {
        // No '=' or ':' found on name[=:]value line
        error = lineno;
      }
    }

#if INI_STOP_ON_FIRST_ERROR
    if (error) {
      break;
    }
#endif
  }
  free(line);
  
  return error;
}


int ini_parse(const char* filename,
              int (*handler)(void*, const char*, const char*, const char*),
              void* user)
{
  FILE* file;
  int error;
  file = fopen(filename, "r");
  if (!file) {
    dev_printf("File not found: %s\n", filename);
    return -1;
  }
  error = ini_parse_file(file, handler, user);
  fclose(file);
  return error;
}
