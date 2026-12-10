#pragma once
#include <iostream>
#include <string>

class Resource  // 资源抽象基类。继承链：Resource → PhysicalResource → Book/Magazine；Resource → ES
{
protected:
    std::string id;
    std::string name;
    std::string category;

public:
    Resource(const std::string& id, const std::string& name,
             const std::string& category);
    virtual ~Resource() = default;

    std::string GetId() const;
    std::string GetName() const;
    std::string GetCategory() const;

    void SetName(const std::string& value);
    void SetCategory(const std::string& value);

    virtual std::string Type() const = 0;  // 纯虚函数：多态接口，派生类必须重写
    virtual bool IsDigital() const = 0;

    virtual bool CanBorrow(std::string& reason) const = 0;
    virtual bool OnBorrow() = 0;
    virtual void OnReturn() = 0;

    virtual void Show(std::ostream& os) const = 0;  // 纯虚函数：把自身信息写入输出流
};

std::ostream& operator<<(std::ostream& os, const Resource& resource);  // 输出流运算符：内部调用虚函数 Show
