AIM:-
This C++ program by which we are doing file reversal of the  contents of a file and save the result in an Assignment1 directory, by using system calls only.

Our main aim is to achive-

1.Block-wise reversal- for flag 0

2.ull-file reversal- for flag 1

3.Partial reversal within a specified range -for flag -2


Description:-

1.For flag -0
    i.The file is divided into blocks of the given size.
    ii.Each block is read, reversed in memory, and then written to  the output file in the same order as read.
    iii.only the order of bytes inside each blocks changes and reversed accordingly

    example-
        file input- ABCDEFGH
        when we run the code for flag 0 by ./a.out input.txt 0 4
        the output will be DCBAHGFE
        because the text dividee into two blocks first block - [ABCD]and second block [EFGH] and reversed accordingly first block content - [DCBA] and second block content [HGFE]

2. For flag 1-
    i.The file is read starting from the end toward the beginning in chunks.
    ii.Each chunk is reversed and written sequentially to the output.
    iii.Total completion of reversal take place

    example- 
    file content - ABCDEFGH
    when we run the code for flag 0 by ./a.out input.txt 1
    the output will be HGFEDCBA

3.For flag 2-
    i.Split the file into 3 parts 
        .Bytes before the start index → to be reversed
        .Bytes between start and end index → remains same
        .Bytes after the end index →to be reversed
    ii.The reversed segments keep their positions relative to the unchanged middle segment.

    example - 
    file content- ABCDEFGH, start ind=2 ,end ind=5
    divide the block in 3 parts [AB] [CDEF] [GH] first and third box to be reversed and second to be keep same

    when we run the code for flag 0 by ./a.out input.txt 2 2 5
    the output will be BACDEFHG




Question-2
This C++ program is a file verification tool that compares two files to check whether the contents matches the contents, depending on a flag value.
    It also:

    1.Verifies if a specified directory exists.
    2.Checks whether file sizes are equal.
    3.Prints detailed file permission information for the files and directory.

    For Flag-0
        checks if newfile is the reverse of oldfile, but it processes them in blocks of a fixed size instead of reading the entire file into memory at once.

            Working

            i.Move both file pointers to the beginning.

            ii.Read blockSize bytes from oldfile into buff1.

            ii.Read the same number of bytes from newfile into buff2.

            iii.Compare buff1 forward with buff2 backward (reverse order).

            iv.Repeat until the entire file is read.

            v.If all blocks match in reverse order → YES, otherwise NO.

            to check run -./a.out Assignment1/2input.txt input.txt Assignment1 0(flag) 4(block size)

    
    For Flag-1
        Checks if the entire newfile is an exact reverse of the oldfile.

        Working:
        i.Uses an 8 MB buffer to read large chunks.

        ii.Starts comparing from:

        iii.The beginning of oldfile

        iv.The end of newfile

        v.Reads chunks from oldfile forward, and chunks from newfile backward.

        vi.Compares byte-by-byte in reverse order.

        vii.Continues until all bytes are verified.

        viii.If any mismatch → return NO, else return YES.

        to check run -./a.out Assignment1/2input.txt input.txt Assignment1 1(flag)


    For Flag-2
        Compares three different sections of the file in different ways.
        first [0 to st-1] in reverse order
        second[st to end]in same order
        third [end+1 to last]in reverse order

        working:
         for first segment:

         Range: 0 → start-1

            The program reads the first start bytes from oldfile and compares them to the last start bytes of newfile in reverse order.

         for second segment:
            Middle segment – Direct comparison

            Range: start → end

            Reads corresponding blocks from both files and compares byte-by-byte in the same order.

            This section remains same;it must match exactly.


          for third segment
            Range: end+1 → EOF

            Reads from oldfile forward and newfile backward, comparing in reverse order.
            

            if mismatch occurrs in any of the above segments return NO. If after checking all segments all remains correct return YES.

