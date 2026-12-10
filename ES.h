#pragma once
#include "Resource.h"

class ES : public Resource  // 直接继承抽象基类，没有库存层
{
    std::string format;
    double sizeMB;

public:
    ES(const std::string& id, const std::string& name,
       const std::string& category, const std::string& format,
       double sizeMB);

    std::string GetFormat() const;
    double GetSizeMB() const;
    std::string Type() const override;

    bool IsDigital() const override;
    bool CanBorrow(std::string& reason) const override;  // 重写全部纯虚函数：多态的实现
    bool OnBorrow() override;
    void OnReturn() override;

    void Show(std::ostream& os) const override;
};
