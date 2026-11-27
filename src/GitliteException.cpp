#include"../include/GitliteException.h"

//GitliteException：构造函数。把消息初始化为空串
GitliteException::GitliteException():message(""){
}

//GitliteException：构造函数。把错误消息保存为msg
GitliteException::GitliteException(const std::string& msg):message(msg){
}

//what：返回保存的错误消息的C风格字符串
const char* GitliteException::what() const noexcept{
    return message.c_str();
}
