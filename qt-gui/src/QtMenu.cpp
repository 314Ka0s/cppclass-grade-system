#include "QtMenu.h"
#include "UiStyle.h"
#include "UiTranslation.h"
#include "TeacherService.h"
#include <QComboBox>
#include <QCompleter>
#include <QGridLayout>
#include <QClipboard>
#include <QApplication>
#include <QShortcut>
#include <QRegularExpression>
#include <cmath>
#include <algorithm>

#include <QAbstractItemView>
#include <QColor>
#include <QFont>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDir>
#include <QEventLoop>
#include <QFileDialog>
#include <QFileInfo>
#include <QFormLayout>
#include <QFrame>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QStackedWidget>
#include <QTableWidget>
#include <QTextEdit>
#include <QUrl>
#include <QVBoxLayout>

using namespace std;

static QLabel* addGradeMetric(QWidget* parent,QHBoxLayout* layout,const QString& title,
                              const QString& name,const QString& detail = {}) {
    QFrame* card = new QFrame(parent);
    card->setObjectName("gradeMetric");
    QVBoxLayout* content = new QVBoxLayout(card);
    content->setContentsMargins(13, 11, 13, 11);
    content->setSpacing(3);

    QLabel* heading = new QLabel(title, card);
    heading->setObjectName("gradeMetricTitle");
    content->addWidget(heading);

    QLabel* value = new QLabel(card);
    value->setObjectName(name);
    content->addWidget(value);
    if (!detail.isEmpty()) {
        QLabel* caption = new QLabel(detail, card);
        caption->setObjectName("gradeMetricTitle");
        content->addWidget(caption);
    }
    content->addStretch();
    layout->addWidget(card, 1);
    return value;
}

static void styleGradeStatus(QTableWidgetItem& cell) {
    const QString status = cell.text();
    cell.setText(GradeUi::label(status));
    if (status == "Passed") {
        cell.setForeground(QColor("#16634c"));
        cell.setBackground(QColor("#e4f6ed"));
    } else if (status == "Failed") {
        cell.setForeground(QColor("#9f352f"));
        cell.setBackground(QColor("#fff0ed"));
    } else if (status == "Not recorded") {
        cell.setForeground(QColor("#52647b"));
        cell.setBackground(QColor("#edf2f8"));
    }

    QFont font = cell.font();
    font.setBold(true);
    cell.setFont(font);
}

QtMenu::QtMenu() {
    setWindowTitle(QStringLiteral("学生成绩管理系统"));
    resize(1060, 690);
    setMinimumSize(830, 560);

    pages = new QStackedWidget(this);
    setCentralWidget(pages);
    buildLoginPage();
    buildWorkspace();

    setStyleSheet(QString::fromUtf8(GradeUi::style));
}

void QtMenu::buildLoginPage() {
    login_page = new QWidget(pages);
    login_page->setObjectName("loginPage");
    QVBoxLayout* layout = new QVBoxLayout(login_page);
    QFrame* card = new QFrame(login_page);
    card->setObjectName("loginCard");
    card->setFixedWidth(422);
    QVBoxLayout* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(30, 30, 30, 30);
    card_layout->setSpacing(14);

    QLabel* title = new QLabel("学生成绩管理系统", card);
    title->setObjectName("brand");
    auto* mark = new QLabel(card);
    mark->setPixmap(GradeUi::icon("Academic records").pixmap(36,36));
    card_layout->addWidget(mark);
    card_layout->addWidget(title);
    auto* subtitle = new QLabel("登录后将根据账号自动进入对应工作台", card);
    subtitle->setObjectName("subtle");
    card_layout->addWidget(subtitle);
    card_layout->addSpacing(8);

    login_username = new QLineEdit(card);
    login_username->setObjectName("loginUsername");
    login_password = new QLineEdit(card);
    login_password->setObjectName("loginPassword");
    login_username->setPlaceholderText("请输入账号");
    login_password->setPlaceholderText("请输入密码");
    card_layout->addWidget(new QLabel("账号", card));
    card_layout->addWidget(login_username);
    card_layout->addWidget(new QLabel("密码", card));
    card_layout->addLayout(GradeUi::passwordRow(login_password));

    login_message = new QLabel(card);
    login_message->setObjectName("loginMessage");
    login_message->setWordWrap(true);
    card_layout->addWidget(login_message);

    QPushButton* submit = new QPushButton("登 录", card);
    submit->setObjectName("signIn");
    card_layout->addWidget(submit);
    connect(submit, &QPushButton::clicked, this, &QtMenu::finishAction);
    connect(login_password, &QLineEdit::returnPressed, this, &QtMenu::finishAction);
    connect(login_username, &QLineEdit::returnPressed, login_password, QOverload<>::of(&QLineEdit::setFocus));

    layout->addStretch();
    layout->addWidget(card, 0, Qt::AlignHCenter);
    layout->addStretch();
    pages->addWidget(login_page);
}

void QtMenu::buildWorkspace() {
    workspace = new QWidget(pages);
    workspace->setObjectName("workspace");
    QVBoxLayout* page = new QVBoxLayout(workspace);
    page->setContentsMargins(22, 18, 22, 22);
    page->setSpacing(14);

    QHBoxLayout* header = new QHBoxLayout;
    QLabel* name = new QLabel("学生成绩管理系统", workspace);
    name->setObjectName("brand");
    identity = new QLabel(workspace);
    identity->setObjectName("identity");
    identity->setTextFormat(Qt::PlainText);
    header->addWidget(name);
    header->addStretch();
    header->addWidget(identity);
    page->addLayout(header);

    QHBoxLayout* panels = new QHBoxLayout;
    panels->setSpacing(14);
    QFrame* navigation = new QFrame(workspace);
    navigation->setObjectName("navigation");
    navigation->setFixedWidth(222);
    QVBoxLayout* nav_layout = new QVBoxLayout(navigation);
    nav_layout->setContentsMargins(14, 16, 14, 14);
    menu_title = new QLabel(navigation);
    menu_title->setObjectName("menuTitle");
    menu_title->setWordWrap(true);
    nav_layout->addWidget(menu_title);
    menu_buttons = new QVBoxLayout;
    menu_buttons->setSpacing(5);
    nav_layout->addLayout(menu_buttons);
    nav_layout->addStretch();
    footer = new QVBoxLayout;
    nav_layout->addLayout(footer);
    panels->addWidget(navigation);

    QFrame* result_card = new QFrame(workspace);
    result_card->setObjectName("resultCard");
    QVBoxLayout* result_layout = new QVBoxLayout(result_card);
    result_layout->setContentsMargins(17, 15, 17, 15);
    result_layout->setSpacing(10);
    breadcrumb = new QLabel(result_card);
    breadcrumb->setObjectName("breadcrumb");
    result_layout->addWidget(breadcrumb);
    result_title = new QLabel(result_card);
    result_title->setTextFormat(Qt::PlainText);
    result_title->setObjectName("resultTitle");
    result_layout->addWidget(result_title);

    shortcuts = new QWidget(result_card);
    auto* grid = new QGridLayout(shortcuts);
    grid->setContentsMargins(0,8,0,0);
    grid->setSpacing(10);
    grid->setColumnStretch(0,1);
    grid->setColumnStretch(1,1);
    result_layout->addWidget(shortcuts);

    grade_overview = new QWidget(result_card);
    QHBoxLayout* grade_metrics = new QHBoxLayout(grade_overview);
    grade_metrics->setContentsMargins(0, 0, 0, 0);
    grade_metrics->setSpacing(9);
    grade_total = addGradeMetric(grade_overview, grade_metrics, "总分", "gradeTotal");
    grade_average = addGradeMetric(grade_overview, grade_metrics, "平均分", "gradeAverage");
    grade_gpa = addGradeMetric(grade_overview, grade_metrics, "平均绩点", "gradeGpa");
    grade_rank = addGradeMetric(grade_overview, grade_metrics, "班级排名", "gradeRank");
    result_layout->addWidget(grade_overview);
    grade_overview->hide();

    result_text = new QTextEdit(result_card);
    result_text->setObjectName("resultText");
    result_text->setReadOnly(true);
    result_text->setAcceptRichText(false);
    result_layout->addWidget(result_text, 1);

    search_bar = new QWidget(result_card);
    auto* tools = new QHBoxLayout(search_bar);
    tools->setContentsMargins(0,0,0,0);
    search = new QLineEdit(search_bar);
    search->setObjectName("tableSearch");
    search->setClearButtonEnabled(true);
    search->setPlaceholderText("搜索当前表格…");
    search->setMaximumWidth(300);
    table_count = new QLabel(search_bar);
    table_count->setObjectName("tableCount");
    tools->addWidget(search);
    tools->addStretch();
    tools->addWidget(table_count);
    result_layout->addWidget(search_bar);
    result_table = new QTableWidget(result_card);
    connect(search, &QLineEdit::textChanged, this, [this](const QString& text) {
        int visible = 0;
        result_table->clearSelection();
        for (int r=0; r<result_table->rowCount(); ++r) {
            bool match = text.trimmed().isEmpty();
            for (int c=0; !match && c<result_table->columnCount(); ++c) {
                auto* cell = result_table->item(r,c);
                match = cell && cell->text().contains(text.trimmed(), Qt::CaseInsensitive);
            }
            result_table->setRowHidden(r,!match);
            visible += match;
        }
        table_count->setText(visible ? QString("显示 %1 / %2 条").arg(visible).arg(result_table->rowCount()) : "没有匹配的记录");
    });
    auto* copy = new QShortcut(QKeySequence::Copy, result_table);
    copy->setContext(Qt::WidgetShortcut);
    connect(copy, &QShortcut::activated, this, [this] {
        auto* cell = result_table->currentItem();
        if (cell && cell->isSelected()) QApplication::clipboard()->setText(cell->text());
    });
    result_table->setObjectName("resultTable");
    result_table->setAlternatingRowColors(true);
    result_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    result_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    result_table->setShowGrid(false);
    result_table->verticalHeader()->hide();
    result_table->verticalHeader()->setDefaultSectionSize(40);
    result_table->horizontalHeader()->setMinimumSectionSize(95);
    result_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    result_layout->addWidget(result_table, 3);

    artifact_buttons = new QVBoxLayout;
    result_layout->addLayout(artifact_buttons);
    result_layout->addStretch(1);
    panels->addWidget(result_card, 1);
    page->addLayout(panels, 1);
    pages->addWidget(workspace);
}

bool QtMenu::readLogin(string& username,string& password,const string& message) {
    if (closed) {
        return false;
    }

    pages->setCurrentWidget(login_page);
    login_page->findChild<QPushButton*>("passwordToggle")->setChecked(false);
    login_message->setText(GradeUi::label(QString::fromStdString(message)));
    login_message->setVisible(!message.empty());
    login_password->clear();
    if (message.empty()) {
        login_username->clear();
        login_username->setFocus();
    } else {
        login_password->setFocus();
    }

    if (!waitForAction()) {
        return false;
    }

    username = login_username->text().toStdString();
    password = login_password->text().toStdString();
    login_password->clear();
    return true;
}

bool QtMenu::readMenu(const string& title,initializer_list<MenuOption> options,int& choice,bool) {
    if (closed) {
        return false;
    }

    displayOutput();
    const QString menu = GradeUi::label(QString::fromStdString(title));
    const bool home = title == "Student menu" || title == "Teacher menu" || title == "Admin menu";
    const bool empty = result_text->isHidden() && result_table->isHidden() && grade_overview->isHidden();
    menu_title->setText(menu);
    breadcrumb->setText(home ? "工作台   /   常用功能" : "工作台   /   " + menu);
    result_title->setText(empty ? (home ? "欢迎回来，" + QString::fromStdString(session_user) : menu)
                               : (current_action.isEmpty() || title == "Class ranking" ? menu : current_action));
    result_title->setStyleSheet(home && empty
        ? "QLabel { color:#183e7b; background:#eaf1ff; border-radius:10px; padding:14px 18px; }" : "");
    clearButtons(menu_buttons);
    clearButtons(footer);
    auto* grid = static_cast<QGridLayout*>(shortcuts->layout());
    while (auto* item = grid->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    shortcuts->setVisible(empty);
    static const QHash<QString,QString> descriptions = {
        {"Academic records","查看排名、模拟与导出成绩"},
        {"Profile and account","个人资料、登录记录与密码"},
        {"Student management","查看名单与维护学生资料"},
        {"Grade management","管理课程成绩与录入记录"},
        {"Class analysis and reports","排名、统计、图表与跟进"},
        {"Change my password","更新当前教师账号的登录密码"},
        {"Class management","添加班级或调整班级名称"},
        {"Course management","维护课程信息与学分"},
        {"Account management","密码重置与账号批量管理"},
        {"Operation logs","查询、导出或清空操作记录"},
        {"Backup and restore","创建快照或从备份恢复数据"}
    };
    int index = 0;
    for (const MenuOption& option : options) {
        const QString key = QString::fromStdString(option.label);
        const QString label = GradeUi::label(key);
        const int number = option.number;
        auto* button = new QPushButton("  " + label, workspace);
        button->setIcon(GradeUi::icon(key));
        button->setIconSize(QSize(19,19));
        button->setObjectName(QString("menuOption%1").arg(number));
        button->setProperty("menuAction", true);
        button->setCheckable(number != 0);
        button->setChecked(!empty && number != 0 && key == action_key);
        (number == 0 ? footer : menu_buttons)->addWidget(button);
        connect(button, &QPushButton::clicked, this, [this, number, key, label]() {
            selected_option = number;
            action_key = number == 0 ? QString() : key;
            current_action = number == 0 ? QString() : label;
            finishAction();
        });
        if (!empty || number == 0) continue;

        // 快捷入口与侧栏共享同一点击路径，保留原有菜单编号和返回行为。
        auto* tile = new QPushButton(shortcuts);
        tile->setObjectName("shortcut");
        tile->setAccessibleName(label);
        tile->setCursor(Qt::PointingHandCursor);
        tile->setMinimumHeight(options.size() > 6 ? 72 : home ? 88 : 68);
        tile->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);
        auto* row = new QHBoxLayout(tile);
        row->setContentsMargins(15,9,14,9);
        row->setSpacing(12);
        auto* image = new QLabel(tile);
        image->setPixmap(GradeUi::icon(key).pixmap(25,25));
        row->addWidget(image);
        auto* stack = new QVBoxLayout;
        stack->setSpacing(4);
        stack->setAlignment(Qt::AlignVCenter);
        auto* caption = new QLabel(label,tile);
        caption->setObjectName("tileTitle");
        stack->addWidget(caption);
        if (descriptions.contains(key)) {
            auto* hint = new QLabel(descriptions.value(key),tile);
            hint->setObjectName("subtle");
            hint->setWordWrap(true);
            stack->addWidget(hint);
        }
        row->addLayout(stack,1);
        auto* arrow = new QLabel("›",tile);
        arrow->setObjectName("arrow");
        row->addWidget(arrow);
        for (auto* child : tile->findChildren<QLabel*>()) child->setAttribute(Qt::WA_TransparentForMouseEvents);
        grid->addWidget(tile,index/2,index%2);
        ++index;
        connect(tile, &QPushButton::clicked, button, &QPushButton::click);
    }

    if (!waitForAction()) {
        return false;
    }

    choice = selected_option;
    clearResult();
    return true;
}

// 下拉列表只提供提示，仍向原业务服务提交编号并由服务校验权限。
static QComboBox* choicesFor(QWidget* parent, const QString& key, const QString& action,
                             Role role, const string& username) {
    DataStore store;
    auto* box = new QComboBox(parent);
    auto add = [box](const string& id, const string& name) {
        QString value = QString::fromStdString(id);
        box->addItem(value + "  ·  " + QString::fromStdString(name), value);
    };
    if (key.startsWith("Student ID") && action != "Add a student" && role != Role::Student) {
        vector<Student> students;
        string error;
        const bool ok = role == Role::Teacher
            ? TeacherService().getMyStudents(store,username,students,error)
            : store.loadStudents("data/students.txt",students);
        if (ok) for (const auto& s : students) add(s.student_id,s.name);
    } else if ((key == "Class ID" || key == "New class ID") && action != "Add a class") {
        vector<ClassInfo> classes;
        vector<string> allowed;
        if (role == Role::Teacher) store.loadTeacherClasses(username,allowed);
        if (store.loadClasses(classes)) {
            for (const auto& c : classes)
                if (role == Role::Admin || find(allowed.begin(),allowed.end(),c.class_id) != allowed.end())
                    add(c.class_id,c.class_name);
        }
    } else if (key.startsWith("Course ID") && action != "Add a course") {
        vector<CourseInfo> courses;
        if (store.loadCourses(courses))
            for (const auto& c : courses) add(c.course_id,c.course_name);
    } else if (key == "Gender" || key == "New gender") {
        box->addItem("男","Male");
        box->addItem("女","Female");
    }
    if (!box->count()) {
        delete box;
        return nullptr;
    }
    box->setEditable(true);
    box->setInsertPolicy(QComboBox::NoInsert);
    box->setCurrentIndex(-1);
    box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    box->completer()->setCompletionMode(QCompleter::PopupCompletion);
    box->completer()->setFilterMode(Qt::MatchContains);
    box->completer()->setCaseSensitivity(Qt::CaseInsensitive);
    box->lineEdit()->setPlaceholderText("输入关键词或展开选择");
    return box;
}

bool QtMenu::readForm(initializer_list<InputField> fields) {
    if (closed) {
        return false;
    }

    QString details = displayOutput();
    if (fields.size() == 1 && fields.begin()->mode == InputMode::Confirm) {
        const InputField& field = *fields.begin();
        field.value = confirm(QString::fromStdString(field.prompt), details) ? "yes" : "no";
        return !closed;
    }

    QDialog dialog(this);
    dialog.setObjectName("operationForm");
    dialog.setWindowTitle(current_action.isEmpty() ? menu_title->text() : current_action);
    dialog.setMinimumWidth(482);
    QVBoxLayout dialog_layout(&dialog);
    dialog_layout.setContentsMargins(24,20,24,20);
    dialog_layout.setSpacing(16);
    auto* title = new QLabel(dialog.windowTitle(),&dialog);
    title->setObjectName("resultTitle");
    dialog_layout.addWidget(title);
    if (!details.isEmpty()) {
        QLabel* hint = new QLabel(details.trimmed(), &dialog);
        hint->setWordWrap(true);
        hint->setTextFormat(Qt::PlainText);
        dialog_layout.addWidget(hint);
    }

    QFormLayout* form = new QFormLayout;
    dialog_layout.addLayout(form);
    form->setSpacing(12);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    struct Editor { QLineEdit* edit; QComboBox* options; bool score; };
    vector<Editor> inputs;
    int index = 0;
    for (const InputField& field : fields) {
        QString key = QString::fromStdString(field.prompt).trimmed();
        if (key.endsWith(':')) key.chop(1);
        const QString label = GradeUi::label(key);
        if (field.mode == InputMode::AccountRole) {
            auto* role_box = new QComboBox(&dialog);
            role_box->setObjectName("accountRole");
            role_box->setAccessibleName(label);
            role_box->setPlaceholderText("请选择角色");
            role_box->addItem("学生", "student");
            role_box->addItem("教师", "teacher");
            role_box->setCurrentIndex(-1);
            inputs.push_back({nullptr, role_box, false});
            form->addRow(label, role_box);
            continue;
        }
        auto* box = choicesFor(&dialog,key,action_key,session_role,session_user);
        auto* edit = box ? box->lineEdit() : new QLineEdit(&dialog);
        edit->setObjectName(QString("formInput%1").arg(index++));
        bool score = key.endsWith("(0-100)");
        if (score) edit->setPlaceholderText("0 至 100，可输入小数");
        inputs.push_back({edit,box,score});
        if (box) {
            box->setAccessibleName(label);
            form->addRow(label,box);
            continue;
        }
        if (field.mode == InputMode::Password || field.mode == InputMode::PasswordToken) {
            form->addRow(label,GradeUi::passwordRow(edit));
            continue;
        }

        if (field.mode == InputMode::File) {
            QHBoxLayout* row = new QHBoxLayout;
            row->addWidget(edit, 1);
            QPushButton* browse = new QPushButton("浏览…", &dialog);
            row->addWidget(browse);
            form->addRow(label, row);
            connect(browse, &QPushButton::clicked, &dialog, [&dialog, edit]() {
                QString filename = QFileDialog::getOpenFileName(&dialog, "选择文件");
                if (!filename.isEmpty()) {
                    edit->setText(QDir::toNativeSeparators(filename));
                }
            });
        } else {
            form->addRow(label, edit);
        }
    }

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    auto* warning = new QLabel(&dialog);
    warning->setObjectName("validation");
    warning->hide();
    dialog_layout.addWidget(warning);
    buttons.button(QDialogButtonBox::Ok)->setText("确定");
    buttons.button(QDialogButtonBox::Ok)->setObjectName("primary");
    buttons.button(QDialogButtonBox::Ok)->setStyleSheet("background:#245dd7; color:white; border-color:#245dd7;");
    buttons.button(QDialogButtonBox::Cancel)->setText("取消");
    dialog_layout.addWidget(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        for (const auto& input : inputs) {
            if (!input.edit && input.options->currentIndex() < 0) {
                warning->setText("请选择学生或教师角色。");
                warning->show();
                input.options->setFocus();
                return;
            }
            if (!input.score) continue;
            bool ok = false;
            double value = input.edit->text().toDouble(&ok);
            if (!ok || !isfinite(value) || value < 0 || value > 100) {
                warning->setText("请输入 0 到 100 之间的成绩，可包含小数。");
                warning->show();
                input.edit->setFocus();
                input.edit->selectAll();
                return;
            }
        }
        dialog.accept();
    });
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (!inputs.empty()) {
        if (inputs.front().edit) inputs.front().edit->setFocus();
        else inputs.front().options->setFocus();
    }

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    size_t i = 0;
    for (const InputField& field : fields) {
        const auto& input = inputs[i++];
        if (!input.edit) {
            field.value = input.options->currentData().toString().toStdString();
            continue;
        }
        QString value = input.edit->text();
        if (input.options) {
            const int match = input.options->findText(value);
            if (match >= 0) value = input.options->itemData(match).toString();
        }
        field.value = value.toStdString();
    }
    return true;
}

void QtMenu::discardLine() {
    // 图形界面每次提交独立的输入控件。
}

ostream& QtMenu::output() {
    return messages;
}

ostream& QtMenu::error() {
    return messages;
}

void QtMenu::showGradeOverview(const GradeOverview& overview) {
    grade_total->setText(QString::number(overview.total, 'f', 2));
    grade_average->setText(QString::number(overview.average, 'f', 2));
    grade_gpa->setText(overview.gpa.empty() ? QStringLiteral("—") : QString::fromStdString(overview.gpa));
    if (!overview.gpa_error.empty()) {
        output() << "GPA unavailable: " << overview.gpa_error << endl;
    }

    QString total_rank = overview.total_rank > 0 ? QString::number(overview.total_rank) : QStringLiteral("—");
    QString average_rank = overview.average_rank > 0 ? QString::number(overview.average_rank) : QStringLiteral("—");
    auto ordinal = [](const QString& value) { return value == "—" ? value : "第 " + value + " 名"; };
    grade_rank->setText("总分  " + ordinal(total_rank) + "\n均分  " + ordinal(average_rank));
    grade_overview->show();
}

void QtMenu::showTable(const vector<string>& columns,const vector<vector<string>>& rows) {
    result_table->clear();
    result_table->setColumnCount(static_cast<int>(columns.size()));
    result_table->setRowCount(static_cast<int>(rows.size()));

    vector<Qt::Alignment> alignments;
    for (size_t col = 0; col < columns.size(); ++col) {
        const string& heading = columns[col];
        bool numeric = heading == "Score" || heading == "Rank" || heading == "Class rank" || heading == "Credits";
        bool status = heading == "Status";
        Qt::Alignment alignment = (numeric ? Qt::AlignRight : (status ? Qt::AlignHCenter : Qt::AlignLeft))
                                 | Qt::AlignVCenter;
        alignments.push_back(alignment);

        QTableWidgetItem* header = new QTableWidgetItem(heading == "Name" && columns[0] != "Student ID" ? QString("名称") : GradeUi::label(QString::fromStdString(heading)));
        header->setTextAlignment(alignment);
        result_table->setHorizontalHeaderItem(static_cast<int>(col), header);
        result_table->horizontalHeader()->setSectionResizeMode(
            static_cast<int>(col), numeric || status ? QHeaderView::ResizeToContents : QHeaderView::Stretch);
    }

    for (size_t row = 0; row < rows.size(); ++row) {
        for (size_t col = 0; col < columns.size() && col < rows[row].size(); ++col) {
            QTableWidgetItem* cell = new QTableWidgetItem(QString::fromStdString(rows[row][col]));
            cell->setTextAlignment(alignments[col]);
            if (columns[col] == "Status") {
                styleGradeStatus(*cell);
            } else if (columns[col] == "Score") {
                bool valid = false;
                const double score = cell->text().toDouble(&valid);
                if (valid && score < 60) cell->setForeground(QColor("#ae342e"));
            } else if (columns[col] == "Credits") {
                cell->setText(GradeUi::label(cell->text()));
            }
            cell->setToolTip(cell->text());
            result_table->setItem(static_cast<int>(row), static_cast<int>(col), cell);
        }
    }
    search_bar->show();
    table_count->setText(rows.empty() ? QString("暂无记录") : QString("共 %1 条").arg(rows.size()));
    result_table->show();
}

void QtMenu::showArtifact(const string& path) {
    QString absolute_path = QFileInfo(QString::fromStdString(path)).absoluteFilePath();
    bool directory = QFileInfo(absolute_path).isDir();
    QString label = directory ? "打开文件夹" : "打开文件";
    if (absolute_path.endsWith(".html", Qt::CaseInsensitive)) {
        label = "在浏览器中查看图表";
    }

    QPushButton* button = new QPushButton(label, workspace);
    button->setObjectName("openArtifact");
    button->setToolTip(QDir::toNativeSeparators(absolute_path));
    artifact_buttons->addWidget(button);
    connect(button, &QPushButton::clicked, this, [this, absolute_path]() {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(absolute_path))) {
            QMessageBox::warning(this, "打开文件", "无法打开文件\n" + absolute_path);
        }
    });
}

void QtMenu::startSession(const string& username,Role role) {
    QString role_name;
    switch (role) {
        case Role::Student:
            role_name = "学生";
            break;
        case Role::Teacher:
            role_name = "教师";
            break;
        case Role::Admin:
            role_name = "管理员";
            break;
    }

    session_user = username;
    session_role = role;
    action_key.clear();
    string login_warnings = messages.str();
    current_action.clear();
    clearResult();
    messages << login_warnings;
    identity->setText(role_name + "  |  " + QString::fromStdString(username));
    pages->setCurrentWidget(workspace);
}

void QtMenu::endSession() {
    QString message = GradeUi::message(QString::fromStdString(messages.str()).trimmed());
    if (!closed && !message.trimmed().isEmpty()) {
        QMessageBox box(QMessageBox::Information, "学生成绩管理系统", message, QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        box.button(QMessageBox::Ok)->setText("确定");
        box.exec();
    }

    clearResult();
    clearButtons(menu_buttons);
    clearButtons(footer);
    session_user.clear();
    identity->clear();
    current_action.clear();
}

void QtMenu::closeEvent(QCloseEvent* event) {
    closed = true;
    finishAction();
    event->accept();
}

bool QtMenu::waitForAction() {
    if (closed) {
        return false;
    }

    QEventLoop loop;
    active_wait = &loop;
    loop.exec();
    active_wait = nullptr;
    return !closed;
}

void QtMenu::finishAction() {
    if (active_wait != nullptr) {
        active_wait->quit();
    }
}

void QtMenu::clearButtons(QVBoxLayout* layout) {
    while (QLayoutItem* item = layout->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

void QtMenu::clearResult() {
    messages.str("");
    messages.clear();
    grade_overview->hide();
    shortcuts->hide();
    search->clear();
    search_bar->hide();
    result_text->clear();
    result_text->hide();
    result_table->clear();
    result_table->setRowCount(0);
    result_table->hide();
    clearButtons(artifact_buttons);
}

QString QtMenu::displayOutput() {
    QString text = QString::fromStdString(messages.str()).trimmed();
    messages.str("");
    messages.clear();
    if (!text.isEmpty()) {
        static const QRegularExpression error("^(Could not|Invalid|Cannot|Duplicate|Enter |Use |Only |Multiple |Fill |Old password|This |The |Grades changed)|not found|already |not assigned|must be|not in your");
        static const QRegularExpression success("saved to |imported:|restored\\.| (added|disabled|deleted|updated|reset|changed|renamed|cleared)\\.");
        const bool failed = error.match(text).hasMatch();
        const bool ok = !failed && success.match(text).hasMatch();
        result_text->setStyleSheet(failed ? "QTextEdit { background:#fff3f1; color:#982f2a; border-color:#f3cdca; }"
            : ok ? "QTextEdit { background:#edf9f3; color:#116746; border-color:#c6e7d7; }" : "");
        text = GradeUi::message(text);
        QString previous = result_text->toPlainText();
        result_text->setPlainText(previous.isEmpty() ? text : previous + "\n\n" + text);
        // 简短反馈不占满页面，长日志仍允许滚动查看。
        result_text->setMaximumHeight(result_text->document()->blockCount() == 1 ? 82 : QWIDGETSIZE_MAX);
        result_text->show();
    }
    return text;
}

bool QtMenu::confirm(const QString& prompt,const QString& details) {
    QString question = GradeUi::question(prompt);
    if (prompt.startsWith("Type yes to clear")) question = "确认清空全部操作日志吗？清空后将记录本次操作。";
    if (prompt.startsWith("Type yes to save")) question = "确认保存这次成绩修改吗？";
    if (prompt.startsWith("Type yes to export")) question = "确认导出待关注学生名单吗？";
    if (prompt.startsWith("Type yes to delete")) question = "确认删除所选课程吗？";
    QMessageBox box(QMessageBox::Question, current_action, question,
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setObjectName("operationConfirmation");
    box.setTextFormat(Qt::PlainText);
    box.button(QMessageBox::Yes)->setText("确认");
    box.button(QMessageBox::No)->setText("取消");
    box.setDefaultButton(QMessageBox::No);
    if (!details.isEmpty()) {
        box.setInformativeText(details);
    }
    return box.exec() == QMessageBox::Yes;
}
