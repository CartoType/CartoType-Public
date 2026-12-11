#include "finddialog.h"
#include "ui_finddialog.h"
#include <QKeyEvent>

FindDialog::FindDialog(QWidget* aParent):
    QDialog(aParent),
    m_ui(new Ui::FindDialog)
    {
    m_ui->setupUi(this);
    m_ui->findText->setFocus();

    // Install event filters once in the constructor.
    m_ui->findText->installEventFilter(this);
    m_ui->findList->installEventFilter(this);

    m_find_param.MaxObjectCount = 64;
    // Exclude boundaries, minor admin areas, railway platforms and bus stops.
    m_find_param.Condition = "@feature_type notin { 'bou', 'aae', 'aaf', 'aag', 'aah', 'aai', 'aaj', 'plf', 'bsp' }";
    m_find_param.StringMatchMethod = CartoType::StringMatchMethod(CartoType::StringMatchMethodFlag::Prefix,
                                                                  CartoType::StringMatchMethodFlag::FoldAccents,
                                                                  CartoType::StringMatchMethodFlag::FoldCase,
                                                                  CartoType::StringMatchMethodFlag::IgnoreWhitespace,
                                                                  CartoType::StringMatchMethodFlag::IgnoreSymbols);
    m_find_param.Merge = true;
    }

void FindDialog::Set(CartoType::Framework& aFramework)
    {
    m_framework = &aFramework;
    m_list_box_index = -1;
    m_lock = 0;

    // Find items in or near the view by preference.
    CartoType::RectFP view;
    m_framework->GetView(view,CartoType::CoordType::Map);
    m_find_param.Location = CartoType::Geometry(view,CartoType::CoordType::Map);

    PopulateList(m_ui->findText->text());
    }

FindDialog::~FindDialog()
    {
    delete m_ui;
    }

CartoType::MapObjectArray FindDialog::FoundObjectArray()
    {
    if (size_t(m_list_box_index) < m_map_object_group_array->size())
        return std::move((*m_map_object_group_array)[m_list_box_index].MapObjectArray);

    CartoType::MapObjectArray a;
    for (auto& p : *m_map_object_group_array)
        {
        for (auto& o : p.MapObjectArray)
            a.push_back(std::move(o));
        }
    return a;
    }

void FindDialog::on_findText_textChanged(const QString& aText)
    {
    if (m_lock)
        return;
    m_lock++;
    PopulateList(aText);
    UpdateMatch();
    m_lock--;
    }

bool FindDialog::eventFilter(QObject* aWatched,QEvent* aEvent)
    {
    if ((aWatched == m_ui->findText || aWatched == m_ui->findList) &&
        aEvent->type() == QEvent::KeyPress)
        {
        auto key_event = static_cast<const QKeyEvent*>(aEvent);
        if (aWatched == m_ui->findText)
            {
            if (key_event->key() == Qt::Key_Down && m_ui->findList->count() > 0)
                {
                m_ui->findList->setFocus();
                return true;
                }
            }
        else
            {
            if (key_event->key() == Qt::Key_Up)
                {
                QModelIndexList index_list { m_ui->findList->selectionModel()->selectedIndexes() };
                if (!index_list.size() || index_list.cbegin()->row() == 0)
                    {
                    m_ui->findText->setFocus();
                    return true;
                    }
                }
            }
        }
    return false;
    }

void FindDialog::PopulateList(const QString& aText)
    {
    if (!m_framework)
        return;

    const uint64_t cur_gen = ++m_find_generation;

    if (aText.isEmpty())
        {
        m_map_object_group_array->clear();
        SetListStrings();
        return;
        }

    CartoType::String text;
    text.Set(aText.utf16());
    if (!text.Length())
        {
        m_map_object_group_array->clear();
        SetListStrings();
        return;
        }

    // Shared pointer allows safe capture in a copyable functor if needed by Qt,
    // though Qt 6 QMetaObject::invokeMethod supports move-only lambdas directly.
    auto find_callback = [this, cur_gen](std::unique_ptr<CartoType::MapObjectGroupArray> aMapObjectGroupArray)
        {
        // Marshal the result onto the GUI thread safely tied to 'this' QObject's lifetime.
        QMetaObject::invokeMethod(this, [this, cur_gen, group_array = std::move(aMapObjectGroupArray)]() mutable
                                  {
                                  // Ignore stale results if a newer search (or empty string clear) happened since.
                                  if (cur_gen != m_find_generation)
                                      return;

                                  m_map_object_group_array = std::move(group_array);
                                  SetListStrings();
                                  }, Qt::QueuedConnection);
        };

    // Find up to 64 items starting with the current text.
    CartoType::FindParam param { m_find_param };
    param.Text = text;
    if (m_ui->fuzzyMatch->isChecked())
        param.StringMatchMethod = CartoType::StringMatchMethod::Fuzzy;
    if (m_ui->symbols->isChecked())
        param.StringMatchMethod -= CartoType::StringMatchMethodFlag::IgnoreSymbols;

    m_framework->FindAsync(find_callback,param,true);
    }

void FindDialog::SetListStrings()
    {
    // Always runs on the GUI thread now! Suppress textChanged feedback while rebuilding the list.
    m_lock++;
    m_ui->findList->clear();
    if (m_map_object_group_array)
        {
        for (const auto& cur_group : *m_map_object_group_array)
            {
            auto qs = QString::fromUtf16(reinterpret_cast<const char16_t*>(cur_group.Name.Data()),
                                         qsizetype(cur_group.Name.Length()));
            m_ui->findList->addItem(qs);
            }
        }
    UpdateMatch();
    m_lock--;
    }

void FindDialog::UpdateMatch()
    {
    m_list_box_index = m_ui->findList->currentRow();
    }

void FindDialog::on_findList_currentTextChanged(const QString& aCurrentText)
    {
    if (m_lock)
        return;
    m_lock++;
    m_ui->findText->setText(aCurrentText);
    UpdateMatch();
    m_lock--;
    }

void FindDialog::on_fuzzyMatch_stateChanged(int /*aCheckState*/)
    {
    PopulateList(m_ui->findText->text());
    }

void FindDialog::on_symbols_stateChanged(int /*aCheckState*/)
    {
    PopulateList(m_ui->findText->text());
    }

void FindDialog::on_findList_itemDoubleClicked(QListWidgetItem* /*aItem*/)
    {
    accept();
    }
