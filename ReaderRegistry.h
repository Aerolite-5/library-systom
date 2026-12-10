#pragma once
#include <string>
#include <vector>

#include "Reader.h"

// 读者快照：把 Student / Teacher 的字段摊平成纯数据，供 DataStore 存盘与读盘
struct ReaderSnapshot
{
    std::string type;        // STUDENT / TEACHER
    std::string id;
    std::string name;
    std::string major;       // 学生：院系
    std::string department;  // 教师：院系
    std::string title;       // 教师：职称
};

class ReaderRegistry
{
    std::vector<Reader*> readers;  // vector 容器：基类指针，元素实际是 Student / Teacher

public:
    ReaderRegistry();
    ~ReaderRegistry();

    ReaderRegistry(const ReaderRegistry&) = delete;
    ReaderRegistry& operator=(const ReaderRegistry&) = delete;

    bool AddStudent(const std::string& id, const std::string& name,
                    const std::string& major, bool quiet = false);
    bool AddTeacher(const std::string& id, const std::string& name,
                    const std::string& department, const std::string& title);
    bool Delete(const std::string& id);

    void ShowAll() const;
    Reader* Find(const std::string& id);
    const Reader* Find(const std::string& id) const;
    const std::vector<Reader*>& All() const;

    std::vector<ReaderSnapshot> Snapshot() const;
    void Restore(const std::vector<ReaderSnapshot>& items);
};
