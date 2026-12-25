/*****************************************************************
 * outline.c
 *
 * Copyright 1999, Clark Cooper
 * All rights reserved.
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the same terms as Perl.
 *
 * Read an XML document from standard input and print an element
 * outline on standard output.
 */

#include <inttypes.h>
#include <string.h>
#include <stdio.h>
#include "expat.h"

/* XML_GetCurrentLineNumber64 was added in Expat 2.9.0; older releases
 * (e.g. MinGW's 2.7.x) only provide XML_GetCurrentLineNumber. */
#if defined(XML_MAJOR_VERSION) && (XML_MAJOR_VERSION > 2 || (XML_MAJOR_VERSION == 2 && XML_MINOR_VERSION >= 9))
#  define EXPAT_LINE_NUMBER(p) XML_GetCurrentLineNumber64(p)
#else
#  define EXPAT_LINE_NUMBER(p) XML_GetCurrentLineNumber(p)
#endif

#define BUFFSIZE	8192

char Buff[BUFFSIZE];

int Depth;

void
start(void *data, const char *el, const char **attr) {
  int i;

  for (i = 0; i < Depth; i++)
    printf("  ");

  printf("%s", el);

  for (i = 0; attr[i]; i += 2) {
    printf(" %s='%s'", attr[i], attr[i + 1]);
  }

  printf("\n");
  Depth++;
}  /* End of start handler */

void
end(void *data, const char *el) {
  Depth--;
}  /* End of end handler */

int
main(int argc, char **argv) {
  XML_Parser p = XML_ParserCreate(NULL);
  if (! p) {
    fprintf(stderr, "Couldn't allocate memory for parser\n");
    exit(-1);
  }

  XML_SetElementHandler(p, start, end);

  for (;;) {
    int done = 1;

    sprintf(Buff, "%s", "<note><to>Tove</to><from>Jani</from><heading>Reminder</heading><body>Don't forget me this weekend!</body></note>");
    int len = strlen(Buff);

    if (! XML_Parse(p, Buff, len, done)) {
      fprintf(stderr, "Parse error at line %" PRIu64 ":\n%s\n",
	      (uint64_t)EXPAT_LINE_NUMBER(p),
	      XML_ErrorString(XML_GetErrorCode(p)));
      exit(-1);
    }

    if (done)
      break;
  }
  return 0;
}  /* End of main */

