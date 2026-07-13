Name: Noah Greer
BlazerId: njgreer
Project: search HW 2

FILES SUBMITTED

search.c   - source code
Makefile   - builds the program
README.txt - this file

HOW TO COMPILE

Run: make

This runs: gcc -Wall -g -o search search.c
and produces an executable called "search".

To clean up the built executable:
    make clean


HOW TO RUN

    ./search
    ./search <dirname>
    ./search -S <dirname>
    ./search -s <bytes> <dirname>
    ./search -f <pattern> <depth> <dirname>

Any of -S, -s, -f can be combined in any order
    ./search -S -f jpg 2 -s 1024 ../programs

If -s and -f are both given a file must satisfy BOTH to be shown.

NOTES

- traverse() recursively walks the directory tree using opendir/readdir/
  closedir and uses lstat() so that symbolic links are
  detected instead of followed. This also avoids infinite loops if a
  symlink points back into a directory that is already being traversed.

- Output is indented with one tab per depth level: the starting
  directory is depth 0 its direct children are depth 1 and keeps going.

- Symbolic links are printed as "name (target)" using readlink().

- Function pointers are used the same way as funcptr.c/Figure 4.22:
  filter_by_size() and filter_by_pattern() both match a single
  "FilterFunc" type. Whichever ones are turned on by the command line
  are stored in the active_filters[] array and passes_all_filters()
  calls each one through its pointer and requires all of them to
  return true before a file is printed.


TESTING

Tested by extracting projects.tar and running:
    ./search projects
and comparing the output structure/indentation to the sample output
given in the assignment (directory name on its own line, contents
indented one tab further than their parent).

Also tested:

- ./search with no arguments from inside a directory with files and
  subdirectories, and from a directory with only files.

- ./search -S to confirm size, permissions string 
and last access time print correctly and that directories show size 0.

- ./search -s <n> with several sizes to confirm only files at or
  under the limit are printed while directories still show.

- ./search -f <pattern> <depth> to confirm only files whose name
  contains the pattern AND whose depth is within range are shown.

- Combined options in different orders (-S -s 10 -f README 2, and
  the same flags reordered) to confirm the result is identical either
  way and that -s/-f are combined with AND logic.

- Created a symbolic link with "ln -s" and confirmed it prints as
  "linkname (target)" and is not recursed into.