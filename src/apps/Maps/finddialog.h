#pragma once

#include <QDialog>
#include <cartotype.h>

namespace Ui
    {
    class FindDialog;
    }
class QListWidgetItem;

class FindDialog: public QDialog
    {
    Q_OBJECT

    public:
    explicit FindDialog(QWidget* aParent);
    ~FindDialog();
    void Set(CartoType::Framework& aFramework);
    CartoType::MapObjectArray FoundObjectArray();

    Ui::FindDialog* m_ui;

    private slots:
    void on_findText_textChanged(const QString& aText);
    void on_findList_currentTextChanged(const QString& aCurrentText);
    void on_fuzzyMatch_stateChanged(int aCheckState);
    void on_symbols_stateChanged(int aCheckState);
    void on_findList_itemDoubleClicked(QListWidgetItem* aItem);

    private:
    void PopulateList(const QString& aText);
    void SetListStrings();
    void UpdateMatch();
    bool eventFilter(QObject* aWatched,QEvent* aEvent) override;

    CartoType::Framework* m_framework = nullptr;
    CartoType::FindParam m_find_param;
    std::unique_ptr<CartoType::MapObjectGroupArray> m_map_object_group_array = std::make_unique<CartoType::MapObjectGroupArray>();
    uint64_t m_find_generation = 0; // Guards against out-of-order async callbacks
    int m_list_box_index = -1;
    int m_lock = 0;
    };
