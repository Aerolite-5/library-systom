#pragma execution_character_set("utf-8")
#include "ReaderRegistry.h"

#include "Student.h"
#include "Teacher.h"

#include <iostream>

ReaderRegistry::ReaderRegistry()
{
    readers.push_back(new Student("5120250001", "胡鑫", "计算机学院"));
    readers.push_back(new Student("5120250002", "高斌", "文学院"));
    readers.push_back(new Student("5120256423", "张想", "历史学院"));
    readers.push_back(new Teacher("T2025001", "李文", "计算机学院", "副教授"));
}

ReaderRegistry::~ReaderRegistry()
{
    for (std::size_t i = 0; i < readers.size(); ++i)
        delete readers[i];  // 基类指针 delete：虚析构；先 delete 再 erase
}

bool ReaderRegistry::AddStudent(const std::string& id, const std::string& name,
                                const std::string& major, bool quiet)
{
    if (id.empty() || name.empty())
    {
        if (!quiet)
            std::cout << "学号和姓名不能为空。\n";
        return false;
    }
    if (Find(id) != nullptr)
    {
        if (!quiet)
            std::cout << "读者编号已存在。\n";
        return false;
    }
    readers.push_back(new Student(id, name, major));
    if (!quiet)
        std::cout << "添加学生成功。\n";
    return true;
}

bool ReaderRegistry::AddTeacher(const std::string& id, const std::string& name,
                                const std::string& department, const std::string& title)
{
    if (id.empty() || name.empty())
    {
        std::cout << "工号和姓名不能为空。\n";
        return false;
    }
    if (Find(id) != nullptr)
    {
        std::cout << "读者编号已存在。\n";
        return false;
    }
    readers.push_back(new Teacher(id, name, department, title));
    std::cout << "添加教师成功。\n";
    return true;
}

bool ReaderRegistry::Delete(const std::string& id)
{
    for (std::size_t i = 0; i < readers.size(); ++i)
    {
        if (readers[i]->GetId() != id)
            continue;
        delete readers[i];
        readers.erase(readers.begin() + static_cast<std::ptrdiff_t>(i));
        std::cout << "删除读者成功。\n";
        return true;
    }
    std::cout << "未找到该读者。\n";
    return false;
}

void ReaderRegistry::ShowAll() const
{
    if (readers.empty())
    {
        std::cout << "暂无读者。\n";
        return;
    }
    for (std::size_t i = 0; i < readers.size(); ++i)
        std::cout << i + 1 << ". " << *readers[i]
                  << " 借期:" << readers[i]->GetLoanDays() << "天\n";  // 虚函数调用：学生 30 天 / 教师 60 天
}

Reader* ReaderRegistry::Find(const std::string& id)
{
    return const_cast<Reader*>(static_cast<const ReaderRegistry&>(*this).Find(id));
}

const Reader* ReaderRegistry::Find(const std::string& id) const
{
    for (std::size_t i = 0; i < readers.size(); ++i)
    {
        if (readers[i]->GetId() == id)
            return readers[i];
    }
    return nullptr;
}

const std::vector<Reader*>& ReaderRegistry::All() const
{
    return readers;
}

std::vector<ReaderSnapshot> ReaderRegistry::Snapshot() const
{
    std::vector<ReaderSnapshot> items;
    items.reserve(readers.size());
    for (std::size_t i = 0; i < readers.size(); ++i)
    {
        const Reader* reader = readers[i];
        ReaderSnapshot item;
        item.id = reader->GetId();
        item.name = reader->GetName();

        const Student* student = dynamic_cast<const Student*>(reader);
        const Teacher* teacher = dynamic_cast<const Teacher*>(reader);
        if (student != nullptr)
        {
            item.type = "STUDENT";
            item.major = student->GetMajor();
        }
        else if (teacher != nullptr)
        {
            item.type = "TEACHER";
            item.department = teacher->GetDepartment();
            item.title = teacher->GetTitle();
        }
        else
        {
            continue;  // 未知读者类型不保存
        }
        items.push_back(item);
    }
    return items;
}

void ReaderRegistry::Restore(const std::vector<ReaderSnapshot>& items)
{
    for (std::size_t i = 0; i < readers.size(); ++i)
        delete readers[i];
    readers.clear();

    for (std::size_t i = 0; i < items.size(); ++i)
    {
        const ReaderSnapshot& item = items[i];
        if (item.type == "STUDENT")
            readers.push_back(new Student(item.id, item.name, item.major));
        else if (item.type == "TEACHER")
            readers.push_back(new Teacher(item.id, item.name, item.department, item.title));
    }
}
