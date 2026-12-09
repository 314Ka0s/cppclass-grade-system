#include "QtMenu.h"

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

    setStyleSheet(R"(
        QMainWindow, QWidget#loginPage, QWidget#workspace { background: #eff3f8; color: #1c2e41; }
        QWidget { font-size: 14px; }
        QFrame#loginCard, QFrame#navigation, QFrame#resultCard {
            background: white; border: 1px solid #dbe4ef; border-radius: 12px;
        }
        QLabel#brand { font-size: 25px; font-weight: bold; color: #122943; }
        QLabel#identity { color: #425973; }
        QLabel#menuTitle { font-size: 16px; font-weight: bold; color: #294966; }
        QLabel#resultTitle { font-size: 22px; font-weight: bold; color: #122943; }
        QLabel#loginMessage { color: #a32a2a; }
        QFrame#gradeMetric { background: #ecf4ff; border: 1px solid #d7e7fb; border-radius: 9px; }
        QLabel#gradeMetricTitle { font-size: 13px; color: #3c5572; }
        QLabel#gradeTotal, QLabel#gradeAverage, QLabel#gradeGpa, QLabel#gradeRank {
            font-size: 25px; font-weight: bold; color: #15375b;
        }
        QPushButton { background: #f0f5fc; color: #203e62; border: 1px solid #d5e4f5;
            border-radius: 7px; padding: 8px 12px; text-align: left; }
        QPushButton:hover { background: #e1edfe; }
        QPushButton:focus { border-color: #3973bb; }
        QPushButton[menuAction="true"]:checked {
            background: #245c9f; color: white; border-color: #245c9f; font-weight: bold;
        }
        QPushButton[menuAction="true"]:checked:focus { border-color: #102d51; }
        QPushButton#signIn { background: #245c9f; color: white; text-align: center; }
        QPushButton#signIn:hover { background: #18477f; }
        QLineEdit { background: white; color: #1c2e41; border: 1px solid #b9cbdd;
            border-radius: 6px; padding: 7px 9px; }
        QLineEdit:focus { border-color: #3973bb; }
        QTextEdit, QTableWidget { background: white; color: #1c2e41; border: 1px solid #dbe4ef;
            border-radius: 6px; selection-background-color: #d4e7ff; selection-color: #132e4e; }
        QTableWidget { alternate-background-color: #f5f8fc; }
        QTableWidget::item { padding: 3px 8px; border-bottom: 1px solid #e4ebf3; }
        QHeaderView::section { background: #ecf3fb; color: #214260; font-weight: bold;
            padding: 8px; border: 0; border-bottom: 1px solid #dbe4ef; }
    )");
}

void QtMenu::buildLoginPage() {
    login_page = new QWidget(pages);
    login_page->setObjectName("loginPage");
    QVBoxLayout* layout = new QVBoxLayout(login_page);
    QFrame* card = new QFrame(login_page);
    card->setObjectName("loginCard");
    card->setFixedWidth(405);
    QVBoxLayout* card_layout = new QVBoxLayout(card);
    card_layout->setContentsMargins(30, 30, 30, 30);
    card_layout->setSpacing(14);

    QLabel* title = new QLabel("Student Grade Manager", card);
    title->setObjectName("brand");
    card_layout->addWidget(title);

    login_username = new QLineEdit(card);
    login_username->setObjectName("loginUsername");
    login_password = new QLineEdit(card);
    login_password->setObjectName("loginPassword");
    login_password->setEchoMode(QLineEdit::Password);

    QFormLayout* form = new QFormLayout;
    form->addRow("Username", login_username);
    form->addRow("Password", login_password);
    card_layout->addLayout(form);

    login_message = new QLabel(card);
    login_message->setObjectName("loginMessage");
    login_message->setWordWrap(true);
    card_layout->addWidget(login_message);

    QPushButton* submit = new QPushButton("Sign in", card);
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
    QLabel* name = new QLabel("Student Grade Manager", workspace);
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
    navigation->setFixedWidth(285);
    QVBoxLayout* nav_layout = new QVBoxLayout(navigation);
    nav_layout->setContentsMargins(14, 16, 14, 14);
    menu_title = new QLabel(navigation);
    menu_title->setObjectName("menuTitle");
    menu_title->setWordWrap(true);
    nav_layout->addWidget(menu_title);
    menu_buttons = new QVBoxLayout;
    menu_buttons->setSpacing(8);
    nav_layout->addLayout(menu_buttons);
    nav_layout->addStretch();
    panels->addWidget(navigation);

    QFrame* result_card = new QFrame(workspace);
    result_card->setObjectName("resultCard");
    QVBoxLayout* result_layout = new QVBoxLayout(result_card);
    result_layout->setContentsMargins(17, 15, 17, 15);
    result_layout->setSpacing(10);
    result_title = new QLabel(result_card);
    result_title->setObjectName("resultTitle");
    result_layout->addWidget(result_title);

    grade_overview = new QWidget(result_card);
    QHBoxLayout* grade_metrics = new QHBoxLayout(grade_overview);
    grade_metrics->setContentsMargins(0, 0, 0, 0);
    grade_metrics->setSpacing(9);
    grade_total = addGradeMetric(grade_overview, grade_metrics, "Total score", "gradeTotal");
    grade_average = addGradeMetric(grade_overview, grade_metrics, "Average", "gradeAverage");
    grade_gpa = addGradeMetric(grade_overview, grade_metrics, "GPA", "gradeGpa");
    grade_rank = addGradeMetric(grade_overview, grade_metrics, "Class rank", "gradeRank", "Total / average");
    result_layout->addWidget(grade_overview);
    grade_overview->hide();

    result_text = new QTextEdit(result_card);
    result_text->setObjectName("resultText");
    result_text->setReadOnly(true);
    result_text->setAcceptRichText(false);
    result_layout->addWidget(result_text, 1);

    result_table = new QTableWidget(result_card);
    result_table->setObjectName("resultTable");
    result_table->setAlternatingRowColors(true);
    result_table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    result_table->setSelectionBehavior(QAbstractItemView::SelectRows);
    result_table->setShowGrid(false);
    result_table->verticalHeader()->hide();
    result_table->verticalHeader()->setDefaultSectionSize(35);
    result_table->horizontalHeader()->setMinimumSectionSize(95);
    result_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    result_layout->addWidget(result_table, 3);

    artifact_buttons = new QVBoxLayout;
    result_layout->addLayout(artifact_buttons);
    result_layout->addStretch();
    panels->addWidget(result_card, 1);
    page->addLayout(panels, 1);
    pages->addWidget(workspace);
}

bool QtMenu::readLogin(string& username,string& password,const string& message) {
    if (closed) {
        return false;
    }

    pages->setCurrentWidget(login_page);
    login_message->setText(QString::fromStdString(message));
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
    menu_title->setText(QString::fromStdString(title));
    result_title->setText(current_action.isEmpty() ? QString::fromStdString(title) : current_action);
    clearButtons(menu_buttons);

    for (const MenuOption& option : options) {
        QString label = QString::fromStdString(option.label);
        if (option.label == "Exit") {
            label = "Sign out";
        }

        QPushButton* button = new QPushButton(label, workspace);
        button->setObjectName(QString("menuOption%1").arg(option.number));
        button->setProperty("menuAction", true);
        button->setCheckable(option.number != 0);
        button->setChecked(option.number != 0 && label == current_action);
        menu_buttons->addWidget(button);
        int number = option.number;
        connect(button, &QPushButton::clicked, this, [this, number, label]() {
            selected_option = number;
            current_action = number == 0 ? QString() : label;
            finishAction();
        });
    }

    if (!waitForAction()) {
        return false;
    }

    choice = selected_option;
    clearResult();
    return true;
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
    dialog.setMinimumWidth(460);
    QVBoxLayout dialog_layout(&dialog);
    if (!details.isEmpty()) {
        QLabel* hint = new QLabel(details.trimmed(), &dialog);
        hint->setWordWrap(true);
        hint->setTextFormat(Qt::PlainText);
        dialog_layout.addWidget(hint);
    }

    QFormLayout* form = new QFormLayout;
    dialog_layout.addLayout(form);
    vector<QLineEdit*> inputs;
    int index = 0;
    for (const InputField& field : fields) {
        QString label = QString::fromStdString(field.prompt).trimmed();
        if (label.endsWith(':')) {
            label.chop(1);
        }
        QLineEdit* edit = new QLineEdit(&dialog);
        edit->setObjectName(QString("formInput%1").arg(index++));
        if (field.mode == InputMode::Password || field.mode == InputMode::PasswordToken) {
            edit->setEchoMode(QLineEdit::Password);
        }
        inputs.push_back(edit);

        if (field.mode == InputMode::File) {
            QHBoxLayout* row = new QHBoxLayout;
            row->addWidget(edit, 1);
            QPushButton* browse = new QPushButton("Browse...", &dialog);
            row->addWidget(browse);
            form->addRow(label, row);
            connect(browse, &QPushButton::clicked, &dialog, [&dialog, edit]() {
                QString filename = QFileDialog::getOpenFileName(&dialog, "Choose an input file");
                if (!filename.isEmpty()) {
                    edit->setText(QDir::toNativeSeparators(filename));
                }
            });
        } else {
            form->addRow(label, edit);
        }
    }

    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    dialog_layout.addWidget(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (!inputs.empty()) {
        inputs.front()->setFocus();
    }

    if (dialog.exec() != QDialog::Accepted) {
        return false;
    }

    size_t i = 0;
    for (const InputField& field : fields) {
        field.value = inputs[i++]->text().toStdString();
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
    grade_rank->setText(total_rank + " / " + average_rank);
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

        QTableWidgetItem* header = new QTableWidgetItem(QString::fromStdString(heading));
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
            }
            result_table->setItem(static_cast<int>(row), static_cast<int>(col), cell);
        }
    }
    result_table->show();
}

void QtMenu::showArtifact(const string& path) {
    QString absolute_path = QFileInfo(QString::fromStdString(path)).absoluteFilePath();
    bool directory = QFileInfo(absolute_path).isDir();
    QString label = directory ? "Open folder" : "Open file";
    if (absolute_path.endsWith(".html", Qt::CaseInsensitive)) {
        label = "Open chart in browser";
    }

    QPushButton* button = new QPushButton(label, workspace);
    button->setObjectName("openArtifact");
    button->setToolTip(QDir::toNativeSeparators(absolute_path));
    artifact_buttons->addWidget(button);
    connect(button, &QPushButton::clicked, this, [this, absolute_path]() {
        if (!QDesktopServices::openUrl(QUrl::fromLocalFile(absolute_path))) {
            QMessageBox::warning(this, "Open file", "Could not open:\n" + absolute_path);
        }
    });
}

void QtMenu::startSession(const string& username,Role role) {
    QString role_name;
    switch (role) {
        case Role::Student:
            role_name = "Student";
            break;
        case Role::Teacher:
            role_name = "Teacher";
            break;
        case Role::Admin:
            role_name = "Administrator";
            break;
    }

    string login_warnings = messages.str();
    current_action.clear();
    clearResult();
    messages << login_warnings;
    identity->setText(role_name + "  |  " + QString::fromStdString(username));
    pages->setCurrentWidget(workspace);
}

void QtMenu::endSession() {
    QString message = QString::fromStdString(messages.str());
    if (!closed && !message.trimmed().isEmpty()) {
        QMessageBox box(QMessageBox::Information, "Student Grade Manager", message, QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        box.exec();
    }

    clearResult();
    clearButtons(menu_buttons);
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
        QString previous = result_text->toPlainText();
        result_text->setPlainText(previous.isEmpty() ? text : previous + "\n\n" + text);
        result_text->show();
    }
    return text;
}

bool QtMenu::confirm(const QString& prompt,const QString& details) {
    QString question = prompt.trimmed();
    int instruction = question.indexOf("Type yes");
    if (instruction >= 0) {
        QString action = question.mid(instruction + QString("Type yes to ").size()).trimmed();
        if (action.endsWith(':')) {
            action.chop(1);
        }
        question = question.left(instruction).trimmed();
        if (question.isEmpty()) {
            question = "Do you want to " + action + "?";
        }
    }

    QMessageBox box(QMessageBox::Question, current_action, question,
                    QMessageBox::Yes | QMessageBox::No, this);
    box.setObjectName("operationConfirmation");
    box.setTextFormat(Qt::PlainText);
    box.setDefaultButton(QMessageBox::No);
    if (!details.isEmpty()) {
        box.setInformativeText(details);
    }
    return box.exec() == QMessageBox::Yes;
}
