#pragma once
#include <string>
#include <vector>

#include "FineBill.h"

class ResourceCatalog;
class ReaderRegistry;

class FineService
{
    ResourceCatalog& resources;
    ReaderRegistry& readers;
    std::vector<FineBill> fines;  // vector 容器：按值保存罚款单
    int nextFineNumber;

public:
    FineService(ResourceCatalog& resources, ReaderRegistry& readers);

    bool IssueFine(const std::string& readerId, const std::string& resourceId,
                   const std::string& reason, double amount);
    void ShowAll() const;
    bool Pay(const std::string& billId);

    // 供 DataStore 存盘 / 读盘使用；恢复时会把下一个单号推到已用最大号之后，避免单号重复
    std::vector<FineBillSnapshot> Snapshot() const;
    void Restore(const std::vector<FineBillSnapshot>& items);
};
