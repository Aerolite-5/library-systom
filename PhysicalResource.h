#pragma once
#include "Resource.h"

class PhysicalResource : public Resource  // 继承 Resource；Book / Magazine 再继承本类
{
    int stock;

protected:
    void ShowStock(std::ostream& os) const;

public:
    PhysicalResource(const std::string& id, const std::string& name,
                     const std::string& category, int stock);

    bool IsDigital() const override;

    bool CanBorrow(std::string& reason) const override;  // 重写虚函数，电子资源 ES 不经过这一层
    bool OnBorrow() override;
    void OnReturn() override;
    bool AddStock(int count, std::string& reason);
    bool ReduceStock(int count, std::string& reason);

    int GetStock() const;
};
