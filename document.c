#include <stdio.h>
#include <dirent.h>
#include <string.h>

struct Literature{
    int id;
    char filename[256];
    char filepath[512];
};

char folderPath[256] = "D:/corse_work/core_math/20_newsgroups";
//这个是文献的文件夹地址，最后要改的，想在自己电脑上运行就把这个改成你的装文献的文件夹的地址
struct Literature literature[30000];
int count = 0;

void scanning(char *folderPath,int *id){
    //这个是扫描的递归，用这个可以扫描存放文献的文件夹，包括文件夹里的文件夹里的文件，会自动记录和编号，不会阅读其中内容
    //会输出id(给文件的id)，filename(文件名),filename(文件地址)
    //想获取文献地址之类的可以用literature[id(输入id-1获取对应的文献，比如想要id为67的文件，这里就应该为66)].filepath
    //上面那一坨注释太长了，重写一个
    //id为67的文件的文件地址是：literature[66].filepath
    //id为67的文件的文件名是：literature[66].filename
    //id为67的文件的文件id是：literature[66].id(?)
    //都得减个1的原因是id一般来讲是从0开始排的，但是我让它从1开始排了，所以引用和实际的id有偏差
    DIR *folder;
    struct dirent *entry;

    folder = opendir(folderPath);

    if (folder == NULL){
        printf("打不开文件夹，拉完了\n");
        return;
    }

    while ((entry = readdir(folder)) != NULL){
        if (strcmp(entry->d_name,".") == 0 || strcmp(entry->d_name,"..") == 0){
            continue;
        }

        char hey[512];

        snprintf(hey , sizeof(hey) , "%s/%s" , folderPath , entry->d_name);

        DIR *guga = opendir(hey);

        if(guga != NULL){

            closedir(guga);
            scanning(hey,id);
        }
        else{
            if(count >= 30000){
                printf("我chovy文件太多了我处理不了,跑路了兄弟跑路了");
                closedir(folder);
                return;
            }

            literature[count].id = *id;
            
            strcpy(literature[count].filename,entry->d_name);
            strcpy(literature[count].filepath,hey);

            printf("%d:%s\n",literature[count].id,literature[count].filename);

            printf("Path: %s\n\n",literature[count].filepath);

            count++;
            (*id)++;
        }      
    }

    closedir(folder);

}

void reading(){
    //这个是阅读的递归，输入文献对应id来打印其内容
    //用这个不用减1，直接输id就行
    //这里为了测试直接写的是scanf来输入id，到时候要用在别处的时候可以写个相近的或者直接改我的，目前先这样
    int readid;
    char line[1024];

    printf("请输入想查找的文件id:");
    scanf("%d",&readid);

    if (readid <1 || readid > count){
        printf("你打开了滚木！\n");
        //玩了个梗，到时候改，就是根本没有这个文件的意思。
        return 1;
    }
    
    FILE *file = fopen(literature[readid - 1].filepath,"r");

    if(file == NULL){
        printf("哦不不不不不不，文件打开失败我无疑是愤怒的。\n");
        return 1;
    }

    while(fgets(line, sizeof(line),file) != NULL){
        printf("%s",line);
    }
    fclose(file);

}

int main(){
    int id = 1;

    scanning(folderPath, &id);
    reading();
    
    return 0;
}