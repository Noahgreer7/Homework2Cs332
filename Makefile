CC = gcc
CFLAGS = -Wall -g
 
search: search.c
	$(CC) $(CFLAGS) -o search search.c
 
clean:
	rm -f search
