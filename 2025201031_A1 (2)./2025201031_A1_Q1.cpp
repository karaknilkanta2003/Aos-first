#include <unistd.h>     // read, write, lseek, close
#include <fcntl.h>      // open
#include <sys/stat.h>   // mkdir, fstat
#include <sys/types.h>  // off_t
#include <cstddef>      // size_t
#include <cstdint>      // uint8_t
#include <string>       // std::string
#include <errno.h>     // errno
#include <stdio.h>     // snprintf
#include <stdlib.h>    // exit
#include <string.h>

static const size_t buffer=8*1024*1024;//8 mb buffer size

int createAssignmentDir(const char* dir_name);//creating directory

int OpenIPFile(const char* path);//input file opening for read

int CreateOPFile(const char* path);//outfut file creation

int GetFS(int fd, off_t* file_size);//fille size

void ShowProgress(off_t written, off_t total);//function for progress bar

ssize_t full_read(int fd, void* buf, size_t count);//function to read whole

ssize_t full_write(int fd, const void* buf, size_t count);//function t full write

void reverseBuffer(uint8_t* buffer, size_t len);//buffer reverse

int reverseBlkWise(int in_fd, int out_fd, size_t block_size, off_t file_size);//block wise buffer reverse for flag 0

int ReverseFF(int in_fd, int out_fd, off_t file_size);//whole file reverse for flag 1

int reverseParRange(int in_fd, int out_fd, off_t file_size, off_t start_idx, off_t end_idx);//partial reverse for flag 2

//openi/p dile returns an interger which is given by open funtion
//open is a system call which takes string directory of the path and the type of operation we want  to do here O_RDONLY means read only
int OpenIPFile(const char* filepath) {
    int pt = open(filepath, O_RDONLY);
    if (pt == -1) {
        perror("Error in opening input");
    }
    return pt;
}

//createdir return an integer means if return value is 0 means success else if -1 faliuare
//mkdir is a system call which make directory with the argument given inside
//and arguments also takes a number in octal
//here 0700 means owner can read-4 write -2 execute-1, group permission-0 means no and other permission -0 means no
int createAssignmentDir(const char* directoryname) {
    if (mkdir(directoryname, 0700) == -1) {
        if (errno == EEXIST) {
            return 0; // already exists
        }
        perror("mkdir");
        return -1;
    }
    return 0;
}

//for creating file - it return non-zero value in success and -1 on faliuare
//O_WRONLY-write only , O_CREAT-create if not exist, O_TRUNC-delete it contevts before writting
//0600 - means read+write , group permission-no ,other permission-no
int CreateOPFile(const char* oppath) {
    int path = open(oppath, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (path == -1) {
        perror("Error in opening output");
    }
    return path;
}

//success- return 0 , faliare - return 0
//fstat stores the data related to size permission etc
int GetFS(int fd, off_t* files) {
    struct stat ft;
    if (fstat(fd, &ft) == -1) {
        perror("fstat");
        return -1;
    }
    *files = ft.st_size;
    return 0;
}

//its a baisc funtion that take total and how much it writes in the file and gives o.p according to that
void ShowProgress(off_t wri, off_t tot) {
    if (tot== 0) return;
    int percent =(wri*100)/tot;

    //temorary stores the o/p to show
    char buf[32];
    int size=snprintf(buf,sizeof(buf), "\r%d%% complete", percent);
    //STDOUT_FILENO file descriptor for o/p
    write(STDOUT_FILENO, buf, size);
}

//ssize_t - used for signed size integer values
ssize_t full_read(int filedes, void* buf, size_t count) {
    size_t seen = 0;//keep tracek how many bytes it read successully
    char* pt = (char*)buf;//pointer to char
    //ptr+1=moves forward by sizeof(char)

    while (seen < count) {
        ssize_t bytes = read(filedes, pt + seen, count - seen);
        //bytes>0->reading ,bytes==0 end of file,bytes<0 error occured
        if (bytes == 0) break; // End of File
        //
        if (bytes == -1) {
            if (errno == EINTR) continue;
            perror("read");
            return -1;
        }
        //increment the seen size by the 
        seen += bytes;
    }
    //gives return how much bytes we have read 
    return seen;
}



//funtion to check all bytes have written or not
ssize_t full_write(int filedes, const void* buf, size_t count) {
    size_t seen = 0;
    const char* pt= (const char*)buf;

    while (seen < count) {
        ssize_t bytes = write(filedes, pt+seen, count -seen);
        if (bytes == -1) {
            //EINTR is an Interrupt(ERROR INTERRUPTED system call)
            if (errno == EINTR) continue;
            perror("write");
            return -1;
        }
        seen+=bytes;
    }
    return seen;
}

//its a simple function for rwversing buffer
void reverseBuffer(uint8_t* buffer, size_t len) {
    if(len==0)return;
    size_t s=0,e=len-1;;
    while(s<e){
        uint8_t temp=buffer[s];//strorin the value in temporaray
        buffer[s]=buffer[e];//doing exchange
        buffer[e]=temp;
        s++;
        e--;
    }
}


int reverseBlkWise(int ipfilede, int outfiled, size_t blocks, off_t files) {
    //allocationg space in heaps
    uint8_t* buff = (uint8_t*)malloc(blocks);
    if (!buffer) {
        perror("malloc");
        return -1;
    }

    off_t totalwri = 0;

    while (totalwri <files) {
        //remaining bytes in file
        size_t rem=files-totalwri;

        // Read min(remaining, block_size)
        size_t toberead;
        if(rem<blocks)toberead=rem;
        else toberead=blocks;

        ssize_t byteread = full_read(ipfilede, buff,toberead);
        if (byteread < 0) {
            free(buff);
            return -1;
        }
        if(byteread== 0) break; //end of file

        //Reverse only the portion read
        reverseBuffer(buff, byteread);

        // Write it
        if (full_write(outfiled, buff, byteread) < 0) {
            free(buff);
            return -1;
        }

        totalwri+= byteread;

        //Progress display
        ShowProgress(totalwri,files);
    }

    //free the space after using
    free(buff);
    return 0;
}



int ReverseFF(int ipfd, int outfd, off_t fsize) {
    size_t chunk = buffer; //8 MB default
    uint8_t* buff = (uint8_t*)malloc(chunk);
    if (!buff) {
        perror("malloc");
        return -1;
    }

    off_t totwri= 0;
    off_t rem = fsize;

    while (rem > 0) {
        // Size of the current chunk (last one might be smaller)
        size_t toberead;
        if(rem<chunk)toberead=rem;
        else toberead=chunk;

        // Move file pointer to start of this chunk
        off_t offset=rem-toberead;
        //lseek moves the cursor to the offset values
        if (lseek(ipfd, offset, SEEK_SET) == -1) {
            perror("lseek");
            free(buff);
            return -1;
        }

        //read the file
        ssize_t bytes_read = full_read(ipfd, buff, toberead);
        if (bytes_read < 0) {
            free(buff);
            return -1;
        }

        //reverse the block
        reverseBuffer(buff, bytes_read);

        // Write to output
        if (full_write(outfd, buff, bytes_read) < 0) {
            free(buff);
            return -1;
        }

        totwri += bytes_read;
        rem-= bytes_read;

        //showing progress
        ShowProgress(totwri, fsize);
    }

    free(buff);
    return 0;
}



int reverseParRange(int ipfd, int opfd, off_t fsize, off_t stind, off_t endind) {
    size_t blksize = buffer;
    uint8_t* buffer = (uint8_t*)malloc(blksize);
    if (!buffer) {
        perror("malloc");
        return -1;

        
    }
    if (stind < 0 || endind< stind || endind >= fsize) {
        const char* msg = "Error: Invalid start or end index\n";
        write(STDERR_FILENO, msg, strlen(msg));
        return 1;
    }

    off_t totalwt = 0;

    //first part [0 to st-1]
    {
        off_t stsize = stind ;
        off_t rem = stsize;
        while (rem > 0) {
            size_t toberead;
            if(rem<blksize){
                toberead=rem;
            }
            else toberead=blksize;

            off_t offset = rem-toberead;

            if (lseek(ipfd, offset, SEEK_SET) == -1) {
                perror("lseek");
                free(buffer);
                return -1;
            }
            ssize_t bytesrem = full_read(ipfd, buffer, toberead);
            if (bytesrem < 0) { 
                free(buffer); 
                return -1; 
            }

            reverseBuffer(buffer, bytesrem);

            if (full_write(opfd, buffer, bytesrem) < 0) {
                free(buffer);
                return -1;
            }

            totalwt += bytesrem;
            rem -= bytesrem;
            ShowProgress(totalwt, fsize);
        }
    }

    // second part [stind to endind]
    {
        off_t scst = stind ;
        off_t stsize;
        if(endind>=scst)stsize=endind-scst+1;
        else stsize=0;

        if (stsize> 0) {
            if (lseek(ipfd, scst, SEEK_SET) == -1) {
                perror("lseek");
                free(buffer);
                return -1;
            }

            off_t rem = stsize;
            while (rem > 0) {
                size_t toberead;
                if(rem<blksize){
                    toberead=rem;
                }
                else toberead=blksize;
                

                ssize_t bytesread = full_read(ipfd, buffer, toberead);
                if (bytesread < 0) { 
                    free(buffer); 
                    return -1; 
                }

                if (full_write(opfd, buffer, bytesread) < 0) {
                    free(buffer);
                    return -1;
                }

                totalwt += bytesread;
                rem -= bytesread;
                ShowProgress(totalwt, fsize);
            }
        }
    }

    //part 3 [endind+1 to last]
    {
        off_t scst = fsize - (endind+1);
        off_t rem = scst;
        while (rem > 0) {
            size_t toberead;
            if(rem<blksize)toberead=rem;
            else toberead=blksize;
            
            off_t offset = endind+1 +(rem -toberead);

            if (lseek(ipfd, offset, SEEK_SET) == -1) {
                perror("lseek");
                free(buffer);
                return -1;
            }
            ssize_t bytesread = full_read(ipfd, buffer,toberead);
            if (bytesread < 0) { 
                free(buffer); 
                return -1; 
            }

            reverseBuffer(buffer, bytesread);

            if (full_write(opfd, buffer, bytesread) < 0) {
                free(buffer);
                return -1;
            }

            totalwt += bytesread;
            rem -= bytesread;
            ShowProgress(totalwt,fsize);
        }
    }

    free(buffer);
    return 0;
}




int main(int argc, char* argv[]) {
    if (argc < 3) {
        const char* usage =
            "Usage:\n"
            "./a.out <input_file> 0 <block_size>\n"
            "./a.out <input_file> 1\n"
            "./a.out <input_file> 2 <start> <end>\n";
        write(STDOUT_FILENO, usage, strlen(usage));
        return 1;
    }

    const char* ipfile = argv[1];
    int flag = atoi(argv[2]);

    // Assignment directory creation
    if (createAssignmentDir("Assignment1") == -1) {
        return 1;
    }

    //creating file-> Assignment1/<flag><input_file>
    char oppath[512];
    snprintf(oppath, sizeof(oppath), "Assignment1/%d%s", flag, ipfile);

    //i/p file opening
    int ipfiledes = OpenIPFile(ipfile);
    if (ipfiledes == -1) return 1;

    //o/p file creation
    int outfiledes = CreateOPFile(oppath);
    if (outfiledes == -1) {
        close(ipfiledes);
        return 1;
    }

    //file size
    off_t file_size;
    if (GetFS(ipfiledes, &file_size) == -1) {
        close(ipfiledes);
        close(outfiledes);
        return 1;
    }

    int result = 0;

    if (flag == 0) {
        if (argc != 4) {
            const char* msg = "Error: Block size Missing for flag 0\n";
            write(STDERR_FILENO, msg, strlen(msg));
            result = 1;
        } else {
            size_t block_size = atoi(argv[3]);
            result = reverseBlkWise(ipfiledes, outfiledes, block_size, file_size);
        }
    }
    else if (flag == 1) {
        result = ReverseFF(ipfiledes, outfiledes, file_size);
    }
    else if (flag == 2) {
        if (argc != 5) {
            const char* msg = "Error: Start and end indices Missing for flag 2\n";
            write(STDERR_FILENO, msg, strlen(msg));
            result = 1;
        } else {
            off_t startind = atoi(argv[3]);
            off_t endind = atoi(argv[4]);
            result = reverseParRange(ipfiledes, outfiledes, file_size, startind, endind);
        }
    }
    else {
        const char* msg = "Error: Flag Invalid\n";
        write(STDERR_FILENO, msg, strlen(msg));
        result = 1;
    }

    // End with newline after progress
    write(STDOUT_FILENO, "\n", 1);

    close(ipfiledes);
    close(outfiledes);

    if(result==0)return 0;
    return 1;
   
}

