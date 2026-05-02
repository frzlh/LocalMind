#ifndef LOCALMIND_UI_SETTINGSDIALOG_H
#define LOCALMIND_UI_SETTINGSDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QComboBox>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QCheckBox>
#include <QPushButton>

namespace LocalMind {
namespace UI {

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget* parent = nullptr);

private slots:
    void onSaveClicked();
    void onTestConnectionClicked();

private:
    void setupUI();
    void loadSettings();
    void saveSettings();

    // AI 设置
    QLineEdit* m_apiUrlEdit;
    QLineEdit* m_apiKeyEdit;
    QLineEdit* m_modelEdit;
    QDoubleSpinBox* m_temperatureSpin;
    QSpinBox* m_maxTokensSpin;
    QSpinBox* m_timeoutSpin;
    QSpinBox* m_topKSpin;
    QCheckBox* m_streamCheck;

    // 搜索设置
    QSpinBox* m_maxResultsSpin;
    QSpinBox* m_snippetLengthSpin;

    QPushButton* m_testBtn;
    QPushButton* m_saveBtn;
    QPushButton* m_cancelBtn;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_SETTINGSDIALOG_H
