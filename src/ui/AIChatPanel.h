#ifndef LOCALMIND_UI_AI_CHAT_PANEL_H
#define LOCALMIND_UI_AI_CHAT_PANEL_H

#include <QWidget>
#include <QString>
#include <QStringList>

#include "../model/AIMessage.h"

class QTextBrowser;
class QLineEdit;
class QPushButton;
class QLabel;

namespace LocalMind {
namespace UI {

class AIChatPanel : public QWidget {
    Q_OBJECT
public:
    explicit AIChatPanel(QWidget* parent = nullptr);

    void appendMessage(const Model::AIMessage& msg);
    void appendStreamChunk(const QString& chunk);
    void finishStream();
    void clearChat();
    void setContextFiles(const QStringList& files);
    bool isStreaming() const { return m_isStreaming; }

signals:
    void questionSubmitted(const QString& question);
    void clearHistoryRequested();

private slots:
    void onSendClicked();
    void onInputReturnPressed();
    void onClearClicked();

private:
    void setupUI();
    void scrollToBottom();
    QString formatMessage(const Model::AIMessage& msg) const;

    QTextBrowser* m_chatDisplay = nullptr;
    QLineEdit* m_inputEdit = nullptr;
    QPushButton* m_sendBtn = nullptr;
    QLabel* m_contextLabel = nullptr;
    QPushButton* m_clearBtn = nullptr;
    bool m_isStreaming = false;
    QString m_streamBuffer;
};

} // namespace UI
} // namespace LocalMind

#endif // LOCALMIND_UI_AI_CHAT_PANEL_H
