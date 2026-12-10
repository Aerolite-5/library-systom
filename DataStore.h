#pragma once

#include <string>

class Account;
class Library;

// 数据持久化层（分文件存储）。
//
// 默认数据目录在可执行文件旁边：library_data/
//   meta.txt       版本与目录说明
//   resources.txt  资源表
//   readers.txt    读者表
//   loans.txt      借阅记录表
//   fines.txt      罚款单表
//   accounts.txt   账号表
//
// 每个文件一行一条记录，字段用 '|' 分隔；以 '#' 开头的是说明行，程序读取时会跳过。
// 旧版单文件 library_data.txt 会在首次启动时自动读入，并迁移到新的分文件目录；
// 原文件保留作备份，确认无误后可手动删除。
class DataStore
{
public:
    explicit DataStore(const std::string& directoryPath);

    const std::string& Path() const;
    std::string DisplayPath() const;  // 转成 UTF-8 编码，便于在控制台正确显示中文路径

    bool Exists() const;

    // 保存 / 读取全部数据。读取失败（目录不存在或格式不对）时返回 false，且不改动内存中的数据。
    bool Save(const Library& library, const Account& account) const;
    bool Load(Library& library, Account& account) const;

    // 首次运行时的初始数据：编号 1、2、3 的三条资源
    static void SeedDefaults(Library& library);

    // 默认数据目录：可执行文件所在目录下的 library_data（与“当前工作目录”无关）
    static std::string DefaultPath();

private:
    std::string path;  // 数据目录，不是单个文件
};
