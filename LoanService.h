#pragma once
#include <string>
#include <vector>

#include "BorrowRecord.h"

class ResourceCatalog;
class ReaderRegistry;

class LoanService
{
    ResourceCatalog& resources;
    ReaderRegistry& readers;
    std::vector<BorrowRecord> records;  // vector 容器：按值保存借阅记录

    int CountActiveLoans(const std::string& readerId) const;

public:
    LoanService(ResourceCatalog& resources, ReaderRegistry& readers);

    bool Borrow(const std::string& resourceId, const std::string& readerId);
    bool Return(const std::string& resourceId, const std::string& readerId);

    void ShowRecords(const std::string& readerId = "") const;
    void ShowRanking() const;

    bool HasActiveLoan(const std::string& readerId) const;
    bool HasActiveLoanForResource(const std::string& resourceId) const;
    const std::vector<BorrowRecord>& Records() const;

    // 供 DataStore 存盘 / 读盘使用：借阅记录整体导出、整体恢复
    std::vector<BorrowRecordSnapshot> Snapshot() const;
    void Restore(const std::vector<BorrowRecordSnapshot>& items);
};
