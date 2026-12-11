#pragma once
#include <QPainter>
#include <QIcon>
#include <QLineEdit>
#include <QPushButton>
#include <QHBoxLayout>

namespace GradeUi {
// 矢量线条按双倍分辨率绘制，无需安装图标字体。
inline QIcon icon(const QString& action, QColor color = QColor("#255ac8")) {
    QPixmap image(48,48);
    image.setDevicePixelRatio(2);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    const auto key = action.toLower();
    if (key == "exit" || key == "back" || key.startsWith("back ")) {
        p.drawLine(4,12,19,12); p.drawLine(4,12,9,7); p.drawLine(4,12,9,17);
        if(key=="exit") p.drawLine(21,5,21,19);
    } else if (key.contains("password") || key.contains("account")) {
        p.drawRoundedRect(4,10,16,11,2,2); p.drawArc(8,3,8,12,0,180*16); p.drawLine(12,14,12,17);
    } else if (key.contains("student") || key.contains("profile")) {
        p.drawEllipse(8,3,8,8); p.drawArc(4,14,16,13,0,180*16);
    } else if (key.contains("analysis") || key.contains("rank") || key.contains("academic") || key.contains("statistic")) {
        p.drawLine(4,20,21,20); p.drawLine(6,15,6,17); p.drawLine(12,9,12,17); p.drawLine(18,4,18,17);
    } else if (key.contains("class") || key.contains("course")) {
        p.drawRoundedRect(3,5,18,14,2,2); p.drawLine(12,5,12,19);
    } else if (key.contains("backup") || key.contains("restore")) {
        p.drawArc(4,4,16,16,135*16,-305*16); p.drawLine(5,3,5,9); p.drawLine(5,9,11,9);
    } else {
        p.drawRoundedRect(5,3,14,18,2,2);
        for(int y : {8,12,16}) p.drawLine(9,y,15,y);
    }
    p.end();
    return QIcon(image);
}

inline QHBoxLayout* passwordRow(QLineEdit* edit) {
    auto* row = new QHBoxLayout;
    auto* toggle = new QPushButton("显示", edit->parentWidget());
    toggle->setObjectName("passwordToggle");
    toggle->setAutoDefault(false);
    toggle->setCheckable(true);
    toggle->setAccessibleName("显示或隐藏密码");
    edit->setEchoMode(QLineEdit::Password);
    QObject::connect(toggle, &QPushButton::toggled, edit, [edit,toggle](bool show) {
        edit->setEchoMode(show ? QLineEdit::Normal : QLineEdit::Password);
        toggle->setText(show ? "隐藏" : "显示");
    });
    row->addWidget(edit,1);
    row->addWidget(toggle);
    return row;
}

inline const char* style = R"(
    QWidget { font-family: "Microsoft YaHei UI", "Microsoft YaHei", "Segoe UI"; font-size:14px; color:#20334e; }
    QMainWindow, #workspace, #loginPage { background:#f2f5fa; }
    #loginCard, #navigation, #resultCard { background:white; border:1px solid #dfe6f0; border-radius:14px; }
    #brand, #resultTitle { color:#152d50; font-weight:bold; font-size:21px; }
    #loginCard #brand { font-size:26px; }
    #menuTitle { color:#586f8d; font-weight:bold; padding:6px 8px; }
    #identity { background:#e4edff; color:#2354a7; padding:6px 14px; border-radius:13px; }
    #subtle, #breadcrumb, #tableCount, #gradeMetricTitle { font-size:13px; color:#526985; }
    #loginMessage, #validation { color:#af312e; }
    #gradeMetric { background:#f0f5ff; border:1px solid #dce9fc; border-radius:10px; }
    #gradeTotal, #gradeAverage, #gradeGpa { font-size:24px; color:#173c78; font-weight:bold; }
    #gradeRank { font-size:14px; font-weight:bold; color:#173c78; }
    QPushButton { padding:8px 12px; border-radius:7px; background:#f2f6fc; border:1px solid #dce5f1; color:#214470; }
    QPushButton:hover { background:#e6effe; }
    QPushButton:pressed { background:#d7e7fc; }
    QPushButton:focus { border-color:#356add; }
    QPushButton[menuAction="true"] { background:white; text-align:left; border:1px solid transparent; padding:9px 10px; }
    QPushButton[menuAction="true"]:hover, QPushButton[menuAction="true"]:focus { background:#f1f6fe; border-color:#c8dbfd; }
    QPushButton[menuAction="true"]:checked { background:#e6efff; color:#174eb5; font-weight:bold; }
    #menuOption0 { color:#4c6281; background:#f4f7fb; }
    #signIn, #primary { background:#245dd7; color:white; font-weight:bold; border:1px solid #245dd7; }
    #signIn:hover, #primary:hover { background:#164cbb; }
    #signIn { padding:11px; font-size:16px; }
    #shortcut { background:#f8faff; border:1px solid #dce6f5; border-radius:11px; padding:0; }
    #shortcut:hover, #shortcut:focus { background:#eef4ff; border-color:#84a9ed; }
    #shortcut QLabel { background:transparent; }
    #shortcut #tileTitle { font-size:16px; font-weight:bold; color:#193963; }
    #shortcut #arrow { font-size:20px; color:#3767bc; }
    QLineEdit, QComboBox { background:white; color:#172e49; padding:8px 10px; border:1px solid #bfcee1; border-radius:7px; }
    QLineEdit:focus, QComboBox:focus { border-color:#2868df; }
    QComboBox QLineEdit { border:none; padding:0; }
    QComboBox QAbstractItemView { background:white; selection-background-color:#dfebff; selection-color:#173960; }
    QDialog { background:#fff; }
    QTextEdit, QTableWidget { background:white; border:1px solid #dce5ef; border-radius:8px; selection-background-color:#d4e7ff; selection-color:#132e4e; }
    QTextEdit { padding:10px; background:#f6f9ff; }
    QTableWidget { alternate-background-color:#f7f9fd; }
    QTableWidget::item { padding:3px 8px; border-bottom:1px solid #e8eef6; }
    QHeaderView::section { background:#eef4fc; color:#214260; font-weight:bold; padding:9px; border:0; border-bottom:1px solid #dbe4ef; }
)";
}
