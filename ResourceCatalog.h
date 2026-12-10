#pragma once
#include <string>
#include <vector>

#include "Category.h"
#include "Resource.h"

// 资源快照：把派生类对象摊平成纯数据，读盘时按 type 还原成 Book / Magazine / ES。
struct ResourceSnapshot
{
    std::string type;       // BOOK / MAGAZINE / ES
    std::string id;
    std::string name;
    std::string category;
    int stock = 0;          // 纸质资源：库存
    std::string author;     // 图书：作者
    std::string publisher;  // 图书：出版社
    std::string issue;      // 杂志：期号
    std::string format;     // 电子资源：格式
    double sizeMB = 0.0;    // 电子资源：大小
};

class ResourceCatalog
{
    std::vector<Resource*> resources;  // vector 容器：基类指针，元素实际是 Book / Magazine / ES
    std::vector<Category> categories;  // vector 容器：分类按值保存

    bool Add(Resource* resource);

public:
    ResourceCatalog();
    ~ResourceCatalog();

    ResourceCatalog(const ResourceCatalog&) = delete;
    ResourceCatalog& operator=(const ResourceCatalog&) = delete;

    bool AddBook(const std::string& id, const std::string& name,
                 const std::string& category, const std::string& author,
                 const std::string& publisher, int stock);
    bool AddMagazine(const std::string& id, const std::string& name,
                     const std::string& category, const std::string& issue,
                     int stock);
    bool AddES(const std::string& id, const std::string& name,
               const std::string& category, const std::string& format,
               double sizeMB);

    bool AddStock(const std::string& resourceId, int count);
    bool ReduceStock(const std::string& resourceId, int count);
    bool Modify(const std::string& id, const std::string& name,
                const std::string& category);
    bool Delete(const std::string& id);

    void ShowOne(const std::string& id) const;
    void ShowAll() const;
    std::vector<Resource*> Search(const std::string& keyword) const;

    Resource* Find(const std::string& id);
    const Resource* Find(const std::string& id) const;

    const std::vector<Category>& Categories() const;
    const std::vector<Resource*>& All() const;

    // 供 DataStore 存盘 / 读盘使用：导出全部资源快照；用快照整体重建资源表
    std::vector<ResourceSnapshot> Snapshot() const;
    void Restore(const std::vector<ResourceSnapshot>& items);
};
