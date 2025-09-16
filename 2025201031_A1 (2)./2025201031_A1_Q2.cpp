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
#include <string.h>     //for string

static const size_t buffer=8*1024*1024;//8 mb buffer size


//function prototypes
void checkper(const char* filedir, const char* filename);

bool vf0(int oldfd, int newfd, size_t block_size);
bool vf1(int oldfd, int newfd, off_t size);
bool vf2(int oldfd, int newfd, off_t size, off_t start, off_t end);


//path -> acutual path
//filename->name of the file
void checkper(const char* filedir, const char* filename) {
    //for getting information about the file typr,permission,size etc
    struct stat ft;
    //if it return -1 ie<0 means contents undefined or error occured
    if (stat(filedir, &ft) < 0) {
        perror(("stat: " + std::string(filedir)).c_str());
        printf("User has read permissions on %s: No\n", filename);
        printf("User has write permission on %s: No\n", filename);
        printf("User has execute permission on %s: No\n", filename);
        printf("Group has read permissions on %s: No\n", filename);
        printf("Group has write permission on %s: No\n", filename);
        printf("Group has execute permission on %s: No\n", filename);
        printf("Others has read permissions on %s: No\n", filename);
        printf("Others has write permission on %s: No\n", filename);
        printf("Others has execute permission on %s: No\n", filename);
        return;
    }
    //st_mod to check file permission bits
    mode_t x = ft.st_mode;

    //user group others

    //user

    //S_IRUSR read permission for user--s_irusr=400
    if (x & S_IRUSR)
        printf("User has read permissions on %s: Yes\n", filename);
    else
        printf("User has read permissions on %s: No\n", filename);

    if (x & S_IWUSR)//s_iwusr write permission for user ->0200
        printf("User has write permission on %s: Yes\n", filename);
    else
        printf("User has write permission on %s: No\n", filename);

    if (x & S_IXUSR)//s_ixusr execute for user ->100
        printf("User has execute permission on %s: Yes\n", filename);
    else
        printf("User has execute permission on %s: No\n", filename);

    // Group
    if (x & S_IRGRP)
        printf("Group has read permissions on %s: Yes\n", filename);
    else
        printf("Group has read permissions on %s: No\n", filename);

    if (x & S_IWGRP)
        printf("Group has write permission on %s: Yes\n", filename);
    else
        printf("Group has write permission on %s: No\n", filename);

    if (x & S_IXGRP)
        printf("Group has execute permission on %s: Yes\n", filename);
    else
        printf("Group has execute permission on %s: No\n", filename);

    // Others
    if (x & S_IROTH)
        printf("Others has read permissions on %s: Yes\n", filename);
    else
        printf("Others has read permissions on %s: No\n", filename);

    if (x & S_IWOTH)
        printf("Others has write permission on %s: Yes\n", filename);
    else
        printf("Others has write permission on %s: No\n", filename);

    if (x & S_IXOTH)
        printf("Others has execute permission on %s: Yes\n", filename);
    else
        printf("Others has execute permission on %s: No\n", filename);
}


//verifying for flag 0
bool vf0(int oldfiledes, int newfiledes, size_t blksize) {
    if (blksize == 0) {
        printf("Block size Invalid\n");
        return 0;
    }

    char *buff1 = (char*)malloc(blksize);
    char *buff2 = (char*)malloc(blksize);
    if (!buff1 || !buff2) {
        perror(" error in allocation of file : malloc");
        free(buff1);
        free(buff2);
        return 0;
    }

    //bring to start
    if (lseek(oldfiledes, 0, SEEK_SET) == -1 || lseek(newfiledes, 0, SEEK_SET) == -1) {
        perror("lseek");
        free(buff1);
        free(buff2);
        return 0;
    }

    ssize_t pt1;
    while (true) {
        //from old file
        pt1 = read(oldfiledes, buff1, blksize);
        if (pt1 > 0) {
            //pt1 bytes from new file
            ssize_t totread = 0;
            while (totread < pt1) {
                ssize_t r = read(newfiledes, buff2 + totread, pt1 - totread);
                if (r <= 0) { 
                    //reading error if any
                    free(buff1);
                    free(buff2);
                    return 0;
                }
                totread += r;
            }

            //check reverse
            size_t s = 0, e = pt1 - 1;
            while (s <= e) {
                if (buff1[s] != buff2[e]) {
                    free(buff1);
                    free(buff2);
                    return 0;
                }
                s++;
                e--;
            }

        } else {
            // EOF or error on old file
            break;
        }
    }
    //check at last where it points
    if (pt1 < 0) {
        perror("read");
        free(buff1);
        free(buff2);
        return 0;
    }

    //making sure it comes to end
    char temp;
    if (read(newfiledes, &temp, 1) > 0) {
        //if extra data return false
        free(buff1);
        free(buff2);
        return 0;
    }

    free(buff1);
    free(buff2);
    return 1;
}



bool vf1(int oldfiledes, int newfiledes, off_t len) {
    //allocating buffer in heap due to larger size
    char *buff1 = (char*)malloc(buffer);
    char *buff2 = (char*)malloc(buffer);

    //if allocation fails return 0
    if (!buff1 || !buff2) {
        perror("malloc");
        //free buffer before returning
        free(buff1);
        free(buff2);
        return 0;
    }

    off_t prev = 0;//prev pointer
    off_t newp=len;//pointer of new file from end

    while (prev<len) {
        //checking the size
        //size_t chunk = (len-prev>=buffer) ? buffer : (size_t)(len - prev);
        size_t block;
        if(len-prev>=buffer)block=buffer;
        else block=(size_t)(len-prev);

        //move to the correct values
        //on faliuare return -1
        //move the pointer to the prev pointer
        if (lseek(oldfiledes, prev, SEEK_SET) == -1) {
            perror("lseek oldfiledes");
            free(buff1); free(buff2);
            return false;
        }
        //bringinr it to block size from last for compairing
        //if return -1 return false
        if (lseek(newfiledes,newp-block,SEEK_SET) == -1) {
            perror("lseek newfiledes");
            free(buff1);
            free(buff2);
            return false;
        }

        //both blocks and store into respective buffer
        ssize_t pt1= read(oldfiledes, buff1, block);
        ssize_t pt2= read(newfiledes, buff2, block);
        //if both not matches return false
        if (pt1!= (ssize_t)block|| pt2!= (ssize_t)block) {
            free(buff1);
            free(buff2);
            return false; //wring bytes , return false
        }

        // Compare each byte to the reversed position
        size_t s=0,e=block-1;
        while(s<=e){
            if(buff1[s]!=buff2[e]){
                //wrongly reversed
                free(buff1);
                free(buff2);
                return false;
            }
            s++;
            e--;
        }
        //update the pointers
        prev=prev+block;
        newp=newp-block;
               
    }

    free(buff1);
    free(buff2);
    return 1;//correctly
}


bool vf2(int oldfiledes, int newfiledes, off_t blocks, off_t st, off_t end) {
    //if the input is undefied print eroor and return false
    if (st < 0 || end < 0 || st >=blocks|| end >=blocks || st >= end) {
        printf("Invalid start/end indices\n");
        return false;
    }

    char *buff1 = (char*)malloc(buffer);
    char *buff2 = (char*)malloc(buffer);
    //if error in allocating return and print error
    if (!buff1 || !buff2) {
        perror("Error in allocating values : malloc");
        free(buff1);
        free(buff2);
        return false;
    }

    //furst part
    off_t p1 = st;
    off_t i=0;
    while(i<p1){
        size_t blk;
        
        if(p1-i>=buffer)blk=buffer;
        else blk=(size_t)(p1-i);

        if(lseek(oldfiledes, i, SEEK_SET) == -1) { 
            perror("lseek oldfd");
            free(buff1); 
            free(buff2); 
            return false; 
        }
        if(lseek(newfiledes, p1 - i - (blk), SEEK_SET) == -1) { 
            perror("lseek newfd"); 
            free(buff1); 
            free(buff2); 
            return false; 
        }

        ssize_t pt1 = read(oldfiledes, buff1,blk);
        ssize_t pt2 = read(newfiledes, buff2,blk);
        if (pt1 != (ssize_t)blk|| pt2 != (ssize_t)blk) {
            free(buff1); 
            free(buff2); 
            return false; 
        }

        size_t s=0,e=blk-1;
        while(s<=e){
            if(buff1[s]!=buff2[e]){
                free(buff1);
                free(buff2);
                return false;
            }
            s++;
            e--;
        }

        
        i +=blk;
    }

    //part -2 [st to end-1] same
    if (st  <= end-1 ) {
        off_t pt2 = st ;
        off_t len = end -pt2+1;
        off_t i=0;

        while(i<len) {
            size_t blk;
            
            if(len-i>=buffer)blk=buffer;
            else blk=(size_t)(len-i);
            if (lseek(oldfiledes,pt2 + i, SEEK_SET) == -1) { 
                perror("lseek oldfd"); 
                free(buff1); 
                free(buff2); 
                return false; 
            }
            if (lseek(newfiledes,pt2 + i, SEEK_SET) == -1) { 
                perror("lseek newfd"); 
                free(buff1); 
                free(buff2); 
                return false; 
            }

            ssize_t pt1 = read(oldfiledes, buff1, blk);
            ssize_t pt2 = read(newfiledes, buff2, blk);
            if (pt1 != (ssize_t)blk || pt2 != (ssize_t)blk) { 
                free(buff1); 
                free(buff2); 
                return false; 
            }
            size_t s=0;
            while(s<=blk-1){
                if (buff1[s] != buff2[s]) { 
                    free(buff1); 
                    free(buff2); 
                    return false; 
                }
                s++;
                
            }
            i +=blk;
        }
    }

    //last pat [end to last]
    off_t pt3 =blocks- end-1;
    off_t j=0;
    while(j<pt3){
        size_t blk;
        
        if(pt3-j>=buffer)blk=buffer;
        else blk=(size_t)(pt3-j);
        if (lseek(oldfiledes, end+1+j, SEEK_SET) == -1) { 
            perror("lseek oldfd"); 
            free(buff1); 
            free(buff2); 
            return false; 
        }
        if (lseek(newfiledes, end+1+ (pt3 -j- blk), SEEK_SET) == -1) { 
            perror("lseek newfd"); 
            free(buff1); 
            free(buff2); 
            return false; 
        }

        ssize_t pt1 = read(oldfiledes, buff1, blk);
        ssize_t pt2 = read(newfiledes, buff2, blk);
        if (pt1 != (ssize_t)blk || pt2 != (ssize_t)blk) { 
            free(buff1); 
            free(buff2); 
            return false; 
        }

        size_t s=0,e=blk-1;
        while(s<=e){
            if (buff1[s] != buff2[e]) { 
                free(buff1); 
                free(buff2); 
                return false; 
            }
            s++;
            e--;
        }
        j +=blk;
    }

    free(buff1);
    free(buff2);
    return true;
}


int main(int argc, char* argv[]) {
    //checking the input if size is less then 5 print error and return
    if (argc < 5) {
        printf("Usage: ./a.out <newfilepath> <oldfilepath> <directory> <flag> [<blockSize>|<start> <end>]\n");
        return 1;
    }

    //storing the arguments in each variable
    const char* newf= argv[1];
    const char* oldf = argv[2];
    const char* direc = argv[3];
    //atoi used for string to int
    int flagval = atoi(argv[4]);

    //directory check
    struct stat stdirec;
    //stat(direc,st_dir)fills with information the file ans s_indir return file type and permission
    bool flag = (stat(direc, &stdirec) == 0 && S_ISDIR(stdirec.st_mode));
    if(flag){
        printf("Directory is created: YES\n");
    }
    else{
        printf("Directory is created: NO\n");
    }
    

    //getting the files
    int filedeso = open(oldf, O_RDONLY);
    if (filedeso < 0) { 
        perror("open oldfile"); 
        return 1; 
    }
    int filedesn = open(newf, O_RDONLY);
    if (filedesn < 0) { 
        perror("open newfile"); 
        close(filedeso); 
        return 1; 
    }

    //taking file size
    struct stat sizeold, sizenew;
    if (fstat(filedeso, &sizeold) == -1) { 
        perror("fstat oldfile"); 
        close(filedeso); 
        close(filedesn); 
        return 1; 
    }
    if (fstat(filedesn, &sizenew) == -1){ 
        perror("fstat newfile"); 
        close(filedeso); 
        close(filedesn); 
        return 1; 
    }

    bool issame = (sizeold.st_size ==sizenew.st_size);
    if(issame){
        printf("Both Files Sizes are Same: YES\n");
    }
    else{
        printf("Both Files Sizes are Same: NO\n");
    }
    

    //now checking extra arguments
    bool correct = false;
    //for flag zero extra argument of blocksize is required
    if (flagval == 0) {
        //if argc ie length is not 6 throe error
        if (argc != 6) {
            printf("Flag 0 requires blockSize argument\n");
        } 
        //length is correct check the file for flag 0
        else {
            size_t blocksize = (size_t)atoll(argv[5]);
            correct = vf0(filedeso, filedesn, blocksize);
        }
    } 
    //for flag 1 no extra arguments is reuired ie length should be 5
    else if (flagval == 1) {
        //if argc ie length is not 6 throew error
        if (argc != 5) {
            printf("Flag 1 requires no extra arguments\n");
        } 
        //length is correct check the file for flag 1
        else {
            correct =vf1(filedeso, filedesn, sizeold.st_size);
        }
    } else if (flagval == 2) {
        //if argc ie length is not 7 throw error
        if (argc != 7) {
            printf("Flag 2 requires start and end arguments\n");
        } 
        //length is correct check the file for flag 2
        else {
            off_t start = atoll(argv[5]);
            off_t end = atoll(argv[6]);
            correct =vf2(filedeso, filedesn, sizeold.st_size, start, end);
        }
    } 
    //if flag value is other than 0 1 2 print error 
    else {
        printf("Invalid flag value\n");
    }

    if(correct){
        printf("Whether file contents are correctly processed: YES\n");
    }
    else{
        printf("Whether file contents are correctly processed: NO\n");
    }

    

    // --- Permissions for each item ---
    checkper(newf, "newfile");
    checkper(oldf, "oldfile");
    checkper(direc, "directory");

    close(filedeso);
    close(filedesn);
    return 0;
}
