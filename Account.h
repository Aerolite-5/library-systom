#pragma once

#include <string>
#include <vector>

struct AccountRecord
{
    std::string username;
    std::string salt;
    std::string passwordHash;
    std::string role;
    std::string readerId;
};

class Account
{
public:
    Account();

    bool Login(const std::string& username, const std::string& password);
    void Logout();
    bool IsLoggedIn() const;
    std::string CurrentUsername() const;

    bool IsAdmin() const;
    std::string CurrentRole() const;
    std::string CurrentReaderId() const;
    bool BindReader(const std::string& readerId);

    bool ChangeCurrentPassword(const std::string& oldPassword, const std::string& newPassword);
    // isAdmin=true 添加管理员账号，否则添加普通用户账号（必须绑定 readerId）
    bool AddAccount(const std::string& username, const std::string& password,
                    bool isAdmin, const std::string& readerId);
    bool DeleteAccount(const std::string& username);

    std::vector<AccountRecord> Records() const;
    bool Restore(const std::vector<AccountRecord>& items);

private:
    std::vector<AccountRecord> entries;  // vector 容器：账号按值保存
    int currentIndex;

    int FindIndex(const std::string& username) const;
    bool VerifyPassword(const AccountRecord& entry, const std::string& password) const;
    void SetPassword(AccountRecord& entry, const std::string& password);

    static std::string Trim(const std::string& text);
    static std::string MakeSalt();
    static std::string HashPassword(const std::string& salt, const std::string& password);
};
