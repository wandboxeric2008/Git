#include"../include/Utils.h"
#include<cstdlib>
#include<iostream>
#include<sys/stat.h>
#include<cstring>

//namespace SHA1：实现SHA-1哈希算法。SHA是哈希机（A~E为五个状态寄存器、Word为80字缓冲区；reset归零、padding补齐、charToWord/shiftLeft/getWord/kt/ft为内部步骤、sha为主流程），sha是全局共享的一台哈希机，sha1是计算指纹的快捷入口
namespace SHA1{
    //reset：把A~E五个状态寄存器恢复为SHA-1规定的初始值
    void SHA::reset(){
        A=0x67452301;
        B=0xEFCDAB89;
        C=0x98BADCFE;
        D=0x10325476;
        E=0xC3D2E1F0;
        return;
    }

    //padding：把message按SHA-1规则补齐（补0x80、补零至64字节整数倍并在末尾8字节写入原始比特长度），返回补齐后的字符串
    std::string SHA::padding(std::string message){
        __int128_t originalByte=message.size(),originalBit=originalByte*8,newByte=(originalByte+9-1)/64*64+64;
        message.resize(newByte,0);
        message[originalByte]=static_cast<char>(1<<7);
        for(__int128_t i=newByte-1;i>=newByte-8;i--,originalBit>>=8){
            message[i]=originalBit%256;
        }
        return message;
    }

    //charToWord：把char按无符号字节转成32位WORD
    SHA::WORD SHA::charToWord(char ch){
        return (BYTE)ch;
    }

    //shiftLeft：把32位x循环左移n位并返回
    SHA::WORD SHA::shiftLeft(WORD x,int n){
        return (x>>(32-n))|(x<<n);
    }

    //getWord：把message中从index起的64字节按大端拆成16个32位字，再按公式扩展成80个字存入Word
    void SHA::getWord(std::string& message,int index){
        for(int i=0;i<=15;i++){
            Word[i]=0;
            for(int j=0;j<=3;j++){
                Word[i]+=(charToWord(message[index+4*i+j])<<(24-8*j));
            }
        }
        for(int i=16;i<=79;i++){
            Word[i]=shiftLeft(Word[i-3]^Word[i-8]^Word[i-14]^Word[i-16],1);
        }
        return;
    }

    //SHA：构造函数。初始化80字缓冲区并调用reset把寄存器归零
    SHA::SHA():Word(80){
        reset();
    }

    //kt：返回SHA-1第t轮使用的32位常量
    SHA::WORD SHA::kt(int t){
        if(t<20){
            return 0x5a827999;
        }
        else if(t<40){
            return 0x6ed9eba1;
        }
        else if(t<60){
            return 0x8f1bbcdc;
        }
        else{
            return 0xca62c1d6;
        }
    }

    //ft：返回SHA-1第t轮对B、C、D三个32位值使用的混合函数结果
    SHA::WORD SHA::ft(int t,WORD B,WORD C,WORD D){
        if(t<=19){
            return ((B&C)|((~B)&D));
        }
        if(t<=39||t>=60){
            return (B^C^D);
        }
        return ((B&C)|(B&D)|(C&D));
    }

    //sha：对message执行完整SHA-1（补齐、按64字节分块、每块80轮搅拌后累加进寄存器），返回40位十六进制指纹
    std::string SHA::sha(std::string message){
        reset();
        message=padding(message);
        int newbyte=message.size();
        for(int i=0;i<=newbyte-1;i+=64){
            getWord(message,i);
            WORD a=A,b=B,c=C,d=D,e=E;
            for(int j=0;j<=79;j++){
                WORD temp=shiftLeft(a,5)+ft(j,b,c,d)+e+kt(j)+Word[j];
                e=d;
                d=c;
                c=shiftLeft(b,30);
                b=a;
                a=temp;
            }
            A+=a;
            B+=b;
            C+=c;
            D+=d;
            E+=e;
        }
        std::stringstream ss;
        ss<<std::hex;
        ss<<std::setw(8)<<std::setfill('0')<<A;
        ss<<std::setw(8)<<std::setfill('0')<<B;
        ss<<std::setw(8)<<std::setfill('0')<<C;
        ss<<std::setw(8)<<std::setfill('0')<<D;
        ss<<std::setw(8)<<std::setfill('0')<<E;
        return ss.str();
    }

    SHA sha;

    //sha1：返回message的SHA-1指纹（40位十六进制）
    std::string sha1(std::string message){
        return sha.sha(message);
    }

    //sha1：返回s1+s2拼接后的SHA-1指纹
    std::string sha1(std::string s1,std::string s2){
        return sha1(s1+s2);
    }

    //sha1：返回s1+s2+s3+s4拼接后的SHA-1指纹
    std::string sha1(std::string s1,std::string s2,std::string s3,std::string s4){
        return sha1(s1+s2+s3+s4);
    }
}

//sha1：返回s1的SHA-1指纹（转发SHA1::sha1）
std::string Utils::sha1(const std::string& s1){
    return SHA1::sha1(s1);
}

//sha1：返回s1+s2拼接后的SHA-1指纹
std::string Utils::sha1(const std::string& s1,const std::string& s2){
    return SHA1::sha1(s1,s2);
}

//sha1：返回s1+s2+s3+s4拼接后的SHA-1指纹
std::string Utils::sha1(const std::string& s1,const std::string& s2,const std::string& s3,const std::string& s4){
    return SHA1::sha1(s1,s2,s3,s4);
}

//sha1：返回字节序列data的SHA-1指纹
std::string Utils::sha1(const std::vector<unsigned char>& data){
    std::string str(data.begin(),data.end());
    return SHA1::sha1(str);
}

//restrictedDelete：仅当filepath的父目录中含有.gitlite时才删除该普通文件并返回是否删除成功；父目录不含.gitlite则抛异常
bool Utils::restrictedDelete(const std::string& filepath){
    size_t pos=filepath.find_last_of("/\\");
    std::string parentDir;
    if(pos==std::string::npos){
        parentDir=".";
    }
    else{
        parentDir=filepath.substr(0,pos);
    }
    std::string gitliteDir=parentDir+"/.gitlite";
    if(!isDirectory(gitliteDir)){
        throw std::invalid_argument("not .gitlite working directory");
    }
    if(!isFile(filepath)){
        return false;
    }
    return (remove(filepath.c_str())==0);
}

//readContents：以二进制读取filepath的全部字节并返回；filepath不是普通文件或打不开则抛异常
std::vector<unsigned char> Utils::readContents(const std::string& filepath){
    if(!isFile(filepath)){
        throw std::invalid_argument("must be a normal file");
    }
    std::ifstream file(filepath,std::ios::binary);
    if(!file.is_open()){
        throw std::invalid_argument("cannot open file");
    }
    file.seekg(0,std::ios::end);
    size_t size=file.tellg();
    file.seekg(0,std::ios::beg);
    std::vector<unsigned char> contents(size);
    if(size>=1){
        file.read(reinterpret_cast<char*>(&contents[0]),size);
    }
    return contents;
}

//readContentsAsString：返回filepath全部内容的string形式
std::string Utils::readContentsAsString(const std::string& filepath){
    auto contents=readContents(filepath);
    return std::string(contents.begin(),contents.end());
}

//writeContents：把content按二进制写入（覆盖）filepath，必要时先创建各级父目录
void Utils::writeContents(const std::string& filepath,const std::string& content){
    size_t pos=filepath.find_last_of("/\\");
    if(pos!=std::string::npos){
        createDirectories(filepath.substr(0,pos));
    }
    std::ofstream file(filepath,std::ios::binary);
    if(!file.is_open()){
        throw std::invalid_argument("cannot create file");
    }
    file.write(content.c_str(),content.size());
    return;
}

//writeContents：把字节序列content按二进制写入（覆盖）filepath，必要时先创建各级父目录
void Utils::writeContents(const std::string& filepath,const std::vector<unsigned char>& content){
    writeContents(filepath,std::string(content.begin(),content.end()));
    return;
}

//plainFilenamesIn：返回dirPath下所有普通文件名（按字典序）；目录不存在或打不开返回空列表
std::vector<std::string> Utils::plainFilenamesIn(const std::string& dirPath){
    std::vector<std::string> files(0);
    DIR* dir=opendir(dirPath.c_str());
    if(dir==nullptr){
        return files;
    }
    struct dirent* entry;
    while((entry=readdir(dir))!=nullptr){
        if(entry->d_type==DT_REG){
            files.push_back(std::string(entry->d_name));
        }
    }
    closedir(dir);
    std::sort(files.begin(),files.end());
    return files;
}

//join：把父路径first与子路径second拼成一个路径（自动补斜杠；任一段为空则返回另一段）
std::string Utils::join(const std::string& first,const std::string& second){
    if(first.size()==0){
        return second;
    }
    if(second.size()==0){
        return first;
    }
    if(first.size()>=1&&(first.back()=='/'||first.back()=='\\')){
        return first+second;
    }
    return first+"/"+second;
}

//join：把first、second、third三段路径拼成一个路径
std::string Utils::join(const std::string& first,const std::string& second,const std::string& third){
    return join(join(first,second),third);
}

//serialize：把字符串obj转成字节向量返回
std::vector<unsigned char> Utils::serialize(const std::string& obj){
    return std::vector<unsigned char>(obj.begin(),obj.end());
}

//message：打印msg并换行
void Utils::message(const std::string& msg){
    std::cout<<msg<<"\n";
    return;
}

//exitWithMessage：打印msg并退出程序（以退出码0结束，评测用它判定失败情况）
void Utils::exitWithMessage(const std::string& msg){
    message(msg);
    std::exit(0);
    return;
}

//exists：判断path是否存在（文件或目录）；存在返回true，否则返回false
bool Utils::exists(const std::string& path){
    struct stat buffer;
    return (stat(path.c_str(),&buffer)==0);
}

//isFile：判断path是否为普通文件；是返回true，否则返回false（不存在也返回false）
bool Utils::isFile(const std::string& path){
    struct stat buffer;
    if(stat(path.c_str(),&buffer)!=0){
        return false;
    }
    return S_ISREG(buffer.st_mode);
}

//isDirectory：判断path是否为目录；是返回true，否则返回false（不存在也返回false）
bool Utils::isDirectory(const std::string& path){
    struct stat buffer;
    if(stat(path.c_str(),&buffer)!=0){
        return false;
    }
    return S_ISDIR(buffer.st_mode);
}

//createDirectories：递归创建path的各级目录（已存在视为成功）；全部创建成功返回true，否则返回false
bool Utils::createDirectories(const std::string& path){
    if(path.size()==0||isDirectory(path)){
        return true;
    }
    size_t pos=path.find_last_of("/\\");
    if(pos!=std::string::npos){
        std::string parent=path.substr(0,pos);
        if(!createDirectories(parent)){
            return false;
        }
    }
    return (mkdir(path.c_str(),0755)==0||isDirectory(path));
}
