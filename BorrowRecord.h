#pragma once
#include <ctime>
#include <iostream>
#include <string>

struct BorrowRecordSnapshot
{
    std::string resourceId;
    std::string resourceName;
    std::string resourceType;
    std::string readerId;
    std::string readerName;
    std::string readerType;
    std::time_t borrowTime = 0;
    std::time_t dueTime = 0;
    std::time_t returnTime = 0;
    bool returned = false;
};

class BorrowRecord  // 值类型；LoanService 用 vector<BorrowRecord> 保存记录
{
    std::string resourceId;
    std::string resourceName;
    std::string resourceType;
    std::string readerId;
    std::string readerName;
    std::string readerType;
    std::time_t borrowTime;
    std::time_t dueTime;
    std::time_t returnTime;
    bool returned;

public:
    BorrowRecord(const std::string& resourceId, const std::string& resourceName,
                 const std::string& resourceType,
                 const std::string& readerId, const std::string& readerName,
                 const std::string& readerType, int loanDays);
    explicit BorrowRecord(const BorrowRecordSnapshot& snapshot);

    std::string GetResourceId() const;
    std::string GetReaderId() const;
    std::string GetBorrowDateText() const;
    std::string GetDueDateText() const;
    std::string GetReturnDateText() const;
    bool IsReturned() const;
    void MarkReturned();

    BorrowRecordSnapshot Snapshot() const;

    void Show(std::ostream& os) const;
};

std::ostream& operator<<(std::ostream& os, const BorrowRecord& record);
