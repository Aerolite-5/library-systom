#pragma execution_character_set("utf-8")
#include "DataStore.h"

#include "Account.h"
#include "BorrowRecord.h"
#include "FineBill.h"
#include "FineService.h"
#include "Library.h"
#include "LoanService.h"
#include "ReaderRegistry.h"
#include "ResourceCatalog.h"

#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <system_error>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace
{
namespace fs = std::filesystem;

const char* kMetaTag = "LIBRARY-DATA-DIR";
const char* kLegacyHeaderTag = "LIBRARY-DATA";
const int kFormatVersion = 2;
const int kLegacyVersion = 1;
const char kSeparator = '|';

const char* kMetaHeader =
    "# 本目录由图书借阅管理系统自动生成；每个文件一张表，字段用 | 分隔";
const char* kResourceHeader =
    "# type|id|name|category|stock|author|publisher|issue|format|sizeMB";
const char* kReaderHeader =
    "# type|id|name|major|department|title";
const char* kLoanHeader =
    "# resourceId|resourceName|resourceType|readerId|readerName|readerType|borrowTime|dueTime|returnTime|returned";
const char* kFineHeader =
    "# billId|readerId|readerName|resourceId|resourceName|reason|amount|billTime|paid";
const char* kAccountHeader =
    "# username|salt|passwordHash|role|readerId";

// ---------------- 字段转义：让名称中的特殊字符不会破坏文件结构 ----------------
std::string Escape(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        const char ch = text[i];
        if (ch == '\\')
            result += "\\\\";
        else if (ch == kSeparator)
            result += "\\p";
        else if (ch == '\n')
            result += "\\n";
        else if (ch == '\r')
            result += "\\r";
        else
            result += ch;
    }
    return result;
}

std::string Unescape(const std::string& text)
{
    std::string result;
    result.reserve(text.size());
    for (std::size_t i = 0; i < text.size(); ++i)
    {
        if (text[i] != '\\' || i + 1 >= text.size())
        {
            result += text[i];
            continue;
        }

        const char next = text[++i];
        if (next == 'p')
            result += kSeparator;
        else if (next == 'n')
            result += '\n';
        else if (next == 'r')
            result += '\r';
        else if (next == '\\')
            result += '\\';
        else
        {
            result += '\\';
            result += next;
        }
    }
    return result;
}

std::vector<std::string> Split(const std::string& line)
{
    std::vector<std::string> fields;
    std::string current;
    for (std::size_t i = 0; i < line.size(); ++i)
    {
        if (line[i] == kSeparator)
        {
            fields.push_back(Unescape(current));
            current.clear();
        }
        else
        {
            current += line[i];
        }
    }
    fields.push_back(Unescape(current));
    return fields;
}

std::string Join(const std::vector<std::string>& fields)
{
    std::string line;
    for (std::size_t i = 0; i < fields.size(); ++i)
    {
        if (i > 0)
            line += kSeparator;
        line += Escape(fields[i]);
    }
    return line;
}

// 取字段：下标越界时返回空串，避免旧存档/坏行导致程序崩溃
std::string Field(const std::vector<std::string>& fields, std::size_t index)
{
    return index < fields.size() ? fields[index] : std::string();
}

int ToInt(const std::string& text, int fallback = 0)
{
    try
    {
        return std::stoi(text);
    }
    catch (...)
    {
        return fallback;
    }
}

double ToDouble(const std::string& text, double fallback = 0.0)
{
    try
    {
        return std::stod(text);
    }
    catch (...)
    {
        return fallback;
    }
}

std::time_t ToTime(const std::string& text)
{
    try
    {
        return static_cast<std::time_t>(std::stoll(text));
    }
    catch (...)
    {
        return 0;
    }
}

std::string ToText(std::time_t value)
{
    return std::to_string(static_cast<long long>(value));
}

std::string ToText(double value)
{
    std::ostringstream text;
    text << std::fixed << std::setprecision(2) << value;
    return text.str();
}

std::string ToText(int value)
{
    return std::to_string(value);
}

bool FileExists(const fs::path& file)
{
    std::error_code ec;
    return fs::exists(file, ec) && !ec;
}

// 写一张表：第一行是列名说明，之后一行一条记录
bool WriteLines(const fs::path& file, const char* header,
                const std::vector<std::string>& lines)
{
    std::ofstream out(file.string().c_str(), std::ios::binary | std::ios::trunc);
    if (!out)
        return false;

    out << header << "\n";
    for (std::size_t i = 0; i < lines.size(); ++i)
        out << lines[i] << "\n";

    out.flush();
    const bool written = out.good();
    out.close();
    return written;
}

// 读一张表：只跳过第一行以 '#' 开头的列名说明；
// 之后即使字段内容以 '#' 开头（例如用户名），也按数据保留
bool ReadLines(const fs::path& file, std::vector<std::string>& lines)
{
    std::ifstream in(file.string().c_str(), std::ios::binary);
    if (!in)
        return false;

    bool firstNonEmpty = true;
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;
        if (firstNonEmpty && line[0] == '#')
        {
            firstNonEmpty = false;
            continue;
        }
        firstNonEmpty = false;
        lines.push_back(line);
    }
    return true;
}

fs::path LegacyPathFor(const std::string& directory)
{
    fs::path dir(directory);
    fs::path parent = dir.parent_path();
    if (parent.empty())
        parent = ".";
    return parent / "library_data.txt";
}

// 数据目录损坏时改名备份，避免下一次保存直接覆盖掉旧数据
void BackupBrokenDirectory(const fs::path& dir)
{
    std::error_code ec;
    fs::path bad = dir.string() + ".bad";
    fs::remove_all(bad, ec);
    ec.clear();
    fs::rename(dir, bad, ec);
    if (!ec)
        std::cout << "旧数据目录已备份为 " << bad.filename().string() << "。\n";
    else
        std::cout << "旧数据目录备份失败：" << ec.message() << "\n";
}

// ---------------- 分文件读取 ----------------
bool LoadResources(const fs::path& file, std::vector<ResourceSnapshot>& items)
{
    std::vector<std::string> lines;
    if (!ReadLines(file, lines))
        return false;

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::vector<std::string> fields = Split(lines[i]);
        ResourceSnapshot item;
        item.type = Field(fields, 0);
        item.id = Field(fields, 1);
        item.name = Field(fields, 2);
        item.category = Field(fields, 3);
        item.stock = ToInt(Field(fields, 4));
        item.author = Field(fields, 5);
        item.publisher = Field(fields, 6);
        item.issue = Field(fields, 7);
        item.format = Field(fields, 8);
        item.sizeMB = ToDouble(Field(fields, 9));
        if (!item.id.empty())
            items.push_back(item);
    }
    return true;
}

bool LoadReaders(const fs::path& file, std::vector<ReaderSnapshot>& items)
{
    std::vector<std::string> lines;
    if (!ReadLines(file, lines))
        return false;

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::vector<std::string> fields = Split(lines[i]);
        ReaderSnapshot item;
        item.type = Field(fields, 0);
        item.id = Field(fields, 1);
        item.name = Field(fields, 2);
        item.major = Field(fields, 3);
        item.department = Field(fields, 4);
        item.title = Field(fields, 5);
        if (!item.id.empty())
            items.push_back(item);
    }
    return true;
}

bool LoadLoans(const fs::path& file, std::vector<BorrowRecordSnapshot>& items)
{
    std::vector<std::string> lines;
    if (!ReadLines(file, lines))
        return false;

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::vector<std::string> fields = Split(lines[i]);
        BorrowRecordSnapshot item;
        item.resourceId = Field(fields, 0);
        item.resourceName = Field(fields, 1);
        item.resourceType = Field(fields, 2);
        item.readerId = Field(fields, 3);
        item.readerName = Field(fields, 4);
        item.readerType = Field(fields, 5);
        item.borrowTime = ToTime(Field(fields, 6));
        item.dueTime = ToTime(Field(fields, 7));
        item.returnTime = ToTime(Field(fields, 8));
        item.returned = Field(fields, 9) == "1";
        if (!item.resourceId.empty() && !item.readerId.empty())
            items.push_back(item);
    }
    return true;
}

bool LoadFines(const fs::path& file, std::vector<FineBillSnapshot>& items)
{
    std::vector<std::string> lines;
    if (!ReadLines(file, lines))
        return false;

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::vector<std::string> fields = Split(lines[i]);
        FineBillSnapshot item;
        item.billId = Field(fields, 0);
        item.readerId = Field(fields, 1);
        item.readerName = Field(fields, 2);
        item.resourceId = Field(fields, 3);
        item.resourceName = Field(fields, 4);
        item.reason = Field(fields, 5);
        item.amount = ToDouble(Field(fields, 6));
        item.billTime = ToTime(Field(fields, 7));
        item.paid = Field(fields, 8) == "1";
        if (!item.billId.empty())
            items.push_back(item);
    }
    return true;
}

bool LoadAccounts(const fs::path& file, std::vector<AccountRecord>& items)
{
    std::vector<std::string> lines;
    if (!ReadLines(file, lines))
        return false;

    for (std::size_t i = 0; i < lines.size(); ++i)
    {
        const std::vector<std::string> fields = Split(lines[i]);
        AccountRecord item;
        item.username = Field(fields, 0);
        item.salt = Field(fields, 1);
        item.passwordHash = Field(fields, 2);
        item.role = Field(fields, 3);
        item.readerId = Field(fields, 4);
        if (!item.username.empty())
            items.push_back(item);
    }
    return true;
}

bool LoadNewFormat(const fs::path& dir, Library& library, Account& account)
{
    std::vector<std::string> metaLines;
    if (!ReadLines(dir / "meta.txt", metaLines) || metaLines.empty())
    {
        std::cout << "数据目录缺少有效的 meta.txt，按损坏处理。\n";
        BackupBrokenDirectory(dir);
        return false;
    }

    const std::vector<std::string> meta = Split(metaLines[0]);
    if (Field(meta, 0) != kMetaTag || ToInt(Field(meta, 1), -1) != kFormatVersion)
    {
        std::cout << "数据目录版本不匹配，按损坏处理。\n";
        BackupBrokenDirectory(dir);
        return false;
    }

    std::vector<ResourceSnapshot> resources;
    std::vector<ReaderSnapshot> readers;
    std::vector<BorrowRecordSnapshot> loans;
    std::vector<FineBillSnapshot> fines;
    std::vector<AccountRecord> accounts;

    const fs::path resourceFile = dir / "resources.txt";
    if (FileExists(resourceFile))
    {
        if (!LoadResources(resourceFile, resources))
        {
            std::cout << "读取 resources.txt 失败。\n";
            BackupBrokenDirectory(dir);
            return false;
        }
    }
    else
    {
        std::cout << "提示：未找到 resources.txt，资源按空表处理。\n";
    }

    const fs::path readerFile = dir / "readers.txt";
    if (FileExists(readerFile))
    {
        if (!LoadReaders(readerFile, readers))
        {
            std::cout << "读取 readers.txt 失败。\n";
            BackupBrokenDirectory(dir);
            return false;
        }
    }
    else
    {
        std::cout << "提示：未找到 readers.txt，读者按空表处理。\n";
    }

    const fs::path loanFile = dir / "loans.txt";
    if (FileExists(loanFile))
    {
        if (!LoadLoans(loanFile, loans))
        {
            std::cout << "读取 loans.txt 失败。\n";
            BackupBrokenDirectory(dir);
            return false;
        }
    }
    else
    {
        std::cout << "提示：未找到 loans.txt，借阅记录按空表处理。\n";
    }

    const fs::path fineFile = dir / "fines.txt";
    if (FileExists(fineFile))
    {
        if (!LoadFines(fineFile, fines))
        {
            std::cout << "读取 fines.txt 失败。\n";
            BackupBrokenDirectory(dir);
            return false;
        }
    }
    else
    {
        std::cout << "提示：未找到 fines.txt，罚款单按空表处理。\n";
    }

    const fs::path accountFile = dir / "accounts.txt";
    if (FileExists(accountFile))
    {
        if (!LoadAccounts(accountFile, accounts))
        {
            std::cout << "读取 accounts.txt 失败。\n";
            BackupBrokenDirectory(dir);
            return false;
        }
    }
    else
    {
        std::cout << "提示：未找到 accounts.txt，保留默认管理员账号。\n";
    }

    library.Resources().Restore(resources);
    library.Readers().Restore(readers);
    library.Loans().Restore(loans);
    library.Fines().Restore(fines);
    if (!accounts.empty() && !account.Restore(accounts))
        std::cout << "存档中的账号数据无效，保留默认账号。\n";
    return true;
}

// ---------------- 旧版单文件读取（LIBRARY-DATA|1） ----------------
bool LoadLegacyFile(const fs::path& file, Library& library, Account& account)
{
    std::ifstream in(file.string().c_str(), std::ios::binary);
    if (!in)
        return false;

    std::vector<ResourceSnapshot> resources;
    std::vector<ReaderSnapshot> readers;
    std::vector<BorrowRecordSnapshot> loans;
    std::vector<FineBillSnapshot> fines;
    std::vector<AccountRecord> accounts;

    bool headerSeen = false;
    std::string line;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (line.empty())
            continue;

        const std::vector<std::string> fields = Split(line);
        const std::string tag = Field(fields, 0);

        if (tag == kLegacyHeaderTag)
        {
            headerSeen = true;
            if (ToInt(Field(fields, 1), -1) != kLegacyVersion)
            {
                std::cout << "旧数据文件版本不匹配。\n";
                return false;
            }
        }
        else if (tag == "RESOURCE")
        {
            ResourceSnapshot item;
            item.type = Field(fields, 1);
            item.id = Field(fields, 2);
            item.name = Field(fields, 3);
            item.category = Field(fields, 4);
            item.stock = ToInt(Field(fields, 5));
            item.author = Field(fields, 6);
            item.publisher = Field(fields, 7);
            item.issue = Field(fields, 8);
            item.format = Field(fields, 9);
            item.sizeMB = ToDouble(Field(fields, 10));
            if (!item.id.empty())
                resources.push_back(item);
        }
        else if (tag == "READER")
        {
            ReaderSnapshot item;
            item.type = Field(fields, 1);
            item.id = Field(fields, 2);
            item.name = Field(fields, 3);
            item.major = Field(fields, 4);
            item.department = Field(fields, 5);
            item.title = Field(fields, 6);
            if (!item.id.empty())
                readers.push_back(item);
        }
        else if (tag == "LOAN")
        {
            BorrowRecordSnapshot item;
            item.resourceId = Field(fields, 1);
            item.resourceName = Field(fields, 2);
            item.resourceType = Field(fields, 3);
            item.readerId = Field(fields, 4);
            item.readerName = Field(fields, 5);
            item.readerType = Field(fields, 6);
            item.borrowTime = ToTime(Field(fields, 7));
            item.dueTime = ToTime(Field(fields, 8));
            item.returnTime = ToTime(Field(fields, 9));
            item.returned = Field(fields, 10) == "1";
            if (!item.resourceId.empty() && !item.readerId.empty())
                loans.push_back(item);
        }
        else if (tag == "FINE")
        {
            FineBillSnapshot item;
            item.billId = Field(fields, 1);
            item.readerId = Field(fields, 2);
            item.readerName = Field(fields, 3);
            item.resourceId = Field(fields, 4);
            item.resourceName = Field(fields, 5);
            item.reason = Field(fields, 6);
            item.amount = ToDouble(Field(fields, 7));
            item.billTime = ToTime(Field(fields, 8));
            item.paid = Field(fields, 9) == "1";
            if (!item.billId.empty())
                fines.push_back(item);
        }
        else if (tag == "ACCOUNT")
        {
            AccountRecord item;
            item.username = Field(fields, 1);
            item.salt = Field(fields, 2);
            item.passwordHash = Field(fields, 3);
            item.role = Field(fields, 4);
            item.readerId = Field(fields, 5);
            if (!item.username.empty())
                accounts.push_back(item);
        }
    }

    if (!headerSeen)
    {
        std::cout << "旧数据文件格式不正确。\n";
        return false;
    }

    library.Resources().Restore(resources);
    library.Readers().Restore(readers);
    library.Loans().Restore(loans);
    library.Fines().Restore(fines);
    if (!accounts.empty() && !account.Restore(accounts))
        std::cout << "存档中的账号数据无效，保留默认账号。\n";
    return true;
}
} // namespace

DataStore::DataStore(const std::string& directoryPath)
    : path(directoryPath)
{
}

const std::string& DataStore::Path() const
{
    return path;
}

std::string DataStore::DisplayPath() const
{
#ifdef _WIN32
    const int wideLength = MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, nullptr, 0);
    if (wideLength > 1)
    {
        std::wstring wide(static_cast<std::size_t>(wideLength), L'\0');
        if (MultiByteToWideChar(CP_ACP, 0, path.c_str(), -1, &wide[0], wideLength) > 0)
        {
            const int utf8Length =
                WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
            if (utf8Length > 1)
            {
                std::string utf8(static_cast<std::size_t>(utf8Length), '\0');
                if (WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, &utf8[0], utf8Length,
                                        nullptr, nullptr) > 0)
                {
                    utf8.pop_back();
                    return utf8;
                }
            }
        }
    }
#endif
    return path;
}

bool DataStore::Exists() const
{
    std::error_code ec;
    if (fs::exists(fs::path(path), ec) || fs::exists(fs::path(path + ".bak"), ec))
        return true;
    return fs::exists(LegacyPathFor(path), ec);
}

std::string DataStore::DefaultPath()
{
#ifdef _WIN32
    char buffer[MAX_PATH] = {};
    const DWORD length = GetModuleFileNameA(nullptr, buffer, static_cast<DWORD>(sizeof(buffer)));
    if (length > 0 && length < sizeof(buffer))
    {
        const std::string exePath(buffer, length);
        const std::size_t slash = exePath.find_last_of("\\/");
        if (slash != std::string::npos)
            return exePath.substr(0, slash + 1) + "library_data";
    }
#endif
    return "library_data";
}

bool DataStore::Save(const Library& library, const Account& account) const
{
    std::error_code ec;
    const fs::path dir(path);
    const fs::path temp = dir.string() + ".tmp";
    const fs::path backup = dir.string() + ".bak";

    fs::remove_all(temp, ec);
    ec.clear();
    fs::create_directories(temp, ec);
    if (ec)
    {
        std::cout << "保存失败：无法创建数据目录 " << DisplayPath() << "：" << ec.message() << "\n";
        return false;
    }

    bool written = true;

    std::vector<std::string> lines;
    const std::vector<ResourceSnapshot> resources = library.Resources().Snapshot();
    for (std::size_t i = 0; i < resources.size(); ++i)
    {
        std::vector<std::string> fields;
        fields.push_back(resources[i].type);
        fields.push_back(resources[i].id);
        fields.push_back(resources[i].name);
        fields.push_back(resources[i].category);
        fields.push_back(ToText(resources[i].stock));
        fields.push_back(resources[i].author);
        fields.push_back(resources[i].publisher);
        fields.push_back(resources[i].issue);
        fields.push_back(resources[i].format);
        fields.push_back(ToText(resources[i].sizeMB));
        lines.push_back(Join(fields));
    }
    written = WriteLines(temp / "resources.txt", kResourceHeader, lines) && written;

    lines.clear();
    const std::vector<ReaderSnapshot> readers = library.Readers().Snapshot();
    for (std::size_t i = 0; i < readers.size(); ++i)
    {
        std::vector<std::string> fields;
        fields.push_back(readers[i].type);
        fields.push_back(readers[i].id);
        fields.push_back(readers[i].name);
        fields.push_back(readers[i].major);
        fields.push_back(readers[i].department);
        fields.push_back(readers[i].title);
        lines.push_back(Join(fields));
    }
    written = WriteLines(temp / "readers.txt", kReaderHeader, lines) && written;

    lines.clear();
    const std::vector<BorrowRecordSnapshot> loans = library.Loans().Snapshot();
    for (std::size_t i = 0; i < loans.size(); ++i)
    {
        std::vector<std::string> fields;
        fields.push_back(loans[i].resourceId);
        fields.push_back(loans[i].resourceName);
        fields.push_back(loans[i].resourceType);
        fields.push_back(loans[i].readerId);
        fields.push_back(loans[i].readerName);
        fields.push_back(loans[i].readerType);
        fields.push_back(ToText(loans[i].borrowTime));
        fields.push_back(ToText(loans[i].dueTime));
        fields.push_back(ToText(loans[i].returnTime));
        fields.push_back(loans[i].returned ? "1" : "0");
        lines.push_back(Join(fields));
    }
    written = WriteLines(temp / "loans.txt", kLoanHeader, lines) && written;

    lines.clear();
    const std::vector<FineBillSnapshot> fines = library.Fines().Snapshot();
    for (std::size_t i = 0; i < fines.size(); ++i)
    {
        std::vector<std::string> fields;
        fields.push_back(fines[i].billId);
        fields.push_back(fines[i].readerId);
        fields.push_back(fines[i].readerName);
        fields.push_back(fines[i].resourceId);
        fields.push_back(fines[i].resourceName);
        fields.push_back(fines[i].reason);
        fields.push_back(ToText(fines[i].amount));
        fields.push_back(ToText(fines[i].billTime));
        fields.push_back(fines[i].paid ? "1" : "0");
        lines.push_back(Join(fields));
    }
    written = WriteLines(temp / "fines.txt", kFineHeader, lines) && written;

    lines.clear();
    const std::vector<AccountRecord> accounts = account.Records();
    for (std::size_t i = 0; i < accounts.size(); ++i)
    {
        std::vector<std::string> fields;
        fields.push_back(accounts[i].username);
        fields.push_back(accounts[i].salt);
        fields.push_back(accounts[i].passwordHash);
        fields.push_back(accounts[i].role);
        fields.push_back(accounts[i].readerId);
        lines.push_back(Join(fields));
    }
    written = WriteLines(temp / "accounts.txt", kAccountHeader, lines) && written;

    lines.clear();
    lines.push_back(std::string(kMetaTag) + kSeparator + ToText(kFormatVersion));
    written = WriteLines(temp / "meta.txt", kMetaHeader, lines) && written;

    if (!written)
    {
        fs::remove_all(temp, ec);
        std::cout << "保存失败：写入分文件数据时出错。\n";
        return false;
    }

    // 整个目录换名：先写 temp，再把旧目录改名为 bak，最后把 temp 改名为正式目录
    if (fs::exists(dir, ec))
    {
        std::error_code removeEc;
        fs::remove_all(backup, removeEc);

        ec.clear();
        fs::rename(dir, backup, ec);
        if (ec)
        {
            fs::remove_all(temp, ec);
            std::cout << "保存失败：无法备份旧数据目录：" << ec.message() << "\n";
            return false;
        }
    }

    ec.clear();
    fs::rename(temp, dir, ec);
    if (ec)
    {
        std::error_code restoreEc;
        if (fs::exists(backup, restoreEc))
            fs::rename(backup, dir, restoreEc);
        fs::remove_all(temp, ec);
        std::cout << "保存失败：无法替换数据目录：" << ec.message() << "\n";
        return false;
    }

    std::error_code cleanEc;
    fs::remove_all(backup, cleanEc);
    return true;
}

bool DataStore::Load(Library& library, Account& account) const
{
    std::error_code ec;
    const fs::path dir(path);
    const fs::path backup = dir.string() + ".bak";
    const fs::path legacy = LegacyPathFor(path);

    // 上次保存如果在“旧目录改名”之后中断，这里把它恢复回来
    if (!fs::exists(dir, ec) && fs::exists(backup, ec))
    {
        ec.clear();
        fs::rename(backup, dir, ec);
        if (ec)
        {
            std::cout << "无法恢复上次备份的数据目录：" << ec.message() << "\n";
            return false;
        }
    }

    if (fs::exists(dir, ec))
        return LoadNewFormat(dir, library, account);

    if (fs::exists(legacy, ec))
    {
        if (!LoadLegacyFile(legacy, library, account))
        {
            std::error_code badEc;
            fs::path bad = legacy.string() + ".bad";
            fs::remove(bad, badEc);
            badEc.clear();
            fs::rename(legacy, bad, badEc);
            if (!badEc)
                std::cout << "旧数据文件已备份为 " << bad.filename().string() << "。\n";
            return false;
        }

        if (Save(library, account))
        {
            // 迁移成功后把旧文件改名，避免下次误以为还在用单文件
            std::error_code renameEc;
            const fs::path legacyBackup = legacy.string() + ".bak";
            fs::remove(legacyBackup, renameEc);
            renameEc.clear();
            fs::rename(legacy, legacyBackup, renameEc);
            if (renameEc)
                std::cout << "提示：旧数据文件改名失败，仍保留为 library_data.txt。\n";
        }
        else
        {
            std::cout << "迁移失败，本次仍使用内存中的数据；退出时会再次尝试保存。\n";
        }
        return true;
    }

    return false;
}

void DataStore::SeedDefaults(Library& library)
{
    std::vector<ResourceSnapshot> resources;

    ResourceSnapshot book;
    book.type = "BOOK";
    book.id = "1";
    book.name = "边城";
    book.category = "文学";
    book.stock = 2;
    book.author = "沈从文";
    book.publisher = "中国人民出版社";
    resources.push_back(book);

    ResourceSnapshot magazine;
    magazine.type = "MAGAZINE";
    magazine.id = "2";
    magazine.name = "读者";
    magazine.category = "文学";
    magazine.stock = 5;
    magazine.issue = "2025-12";
    resources.push_back(magazine);

    ResourceSnapshot electronic;
    electronic.type = "ES";
    electronic.id = "3";
    electronic.name = "数据结构讲义";
    electronic.category = "计算机";
    electronic.format = "PDF";
    electronic.sizeMB = 8.5;
    resources.push_back(electronic);

    library.Resources().Restore(resources);
}
