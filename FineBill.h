#pragma once
#include <ctime>
#include <iostream>
#include <string>

// 罚款单快照：把一条罚款单的字段摊平成纯数据，供 DataStore 存盘与读盘
struct FineBillSnapshot
{
    std::string billId;
    std::string readerId;
    std::string readerName;
    std::string resourceId;
    std::string resourceName;
    std::string reason;
    double amount = 0.0;
    std::time_t billTime = 0;
    bool paid = false;
};

class FineBill
{
    std::string billId;
    std::string readerId;
    std::string readerName;
    std::string resourceId;
    std::string resourceName;
    std::string reason;
    double amount;
    std::time_t billTime;
    bool paid;

public:
    FineBill(const std::string& billId,
             const std::string& readerId, const std::string& readerName,
             const std::string& resourceId, const std::string& resourceName,
             const std::string& reason, double amount);
    explicit FineBill(const FineBillSnapshot& snapshot);

    std::string GetBillId() const;
    std::string GetReaderId() const;
    std::string GetBillDateText() const;
    double GetAmount() const;
    bool IsPaid() const;
    void MarkPaid();

    FineBillSnapshot Snapshot() const;

    void Show(std::ostream& os) const;
};

std::ostream& operator<<(std::ostream& os, const FineBill& bill);
