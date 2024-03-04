## Json类

[TOC]

### 参考网站

参考：https://blog.csdn.net/u012372584/article/details/78901015

官网： http://open-source-parsers.github.io/jsoncpp-docs/doxygen/class_json_1_1_char_reader_builder.html



### 注意事项

#### 使用jsoncpp的[]操作符的时候需要在之前判断是不是member；

```
Json::Value json;
bool re = json.isMember("value")
```

#### 使用的时候需要根据json的type来定操作;

#### 解析Json到String
	ParseJsonToString(std::string &desString, const Json::Value &srcJson);
#### 从String读到Json
	ReadStringToJson(const std::string &desString, Json::Value &srcJson);
#### 插入数据
	使用运算符[]即可插入数值：
	code:
		Json::Value root;
		root["key"]=value; value是既定类型的数值，null，int，double等等
#### 插入数组

```
code:

Json::Value root;
root["data"][0] = 1;
root["data"][1] = 2;

result:
{
	"data"=[1,2];
}
```

#### 删除数据

	removeMember(const char* key, Value* removed)