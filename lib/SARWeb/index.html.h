#ifndef INDEX_HTML_H
#define INDEX_HTML_H

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>SARLink Captive Portal</title>
    <style>
        body {
            background-color: #121212;
            color: #ffffff;
            font-family: Arial, sans-serif;
            margin: 0;
            padding: 0;
            display: flex;
            flex-direction: column;
            height: 100vh;
        }
        header {
            background-color: #d32f2f;
            padding: 15px;
            text-align: center;
            font-size: 24px;
            font-weight: bold;
            box-shadow: 0 4px 6px rgba(0,0,0,0.3);
        }
        #chat-container {
            flex: 1;
            overflow-y: auto;
            padding: 15px;
            display: flex;
            flex-direction: column;
            gap: 10px;
        }
        .message {
            background-color: #333;
            padding: 10px;
            border-radius: 8px;
            word-wrap: break-word;
            max-width: 80%;
        }
        .message.sent {
            background-color: #2e7d32;
            align-self: flex-end;
        }
        .message.received {
            background-color: #424242;
            align-self: flex-start;
        }
        .message .sender {
            font-weight: bold;
            color: #ffb74d;
            margin-bottom: 5px;
            font-size: 0.8em;
        }
        #input-container {
            padding: 15px;
            background-color: #1e1e1e;
            display: flex;
            gap: 10px;
            align-items: center;
        }
        input[type="text"] {
            flex: 1;
            padding: 12px;
            border: none;
            border-radius: 4px;
            background-color: #333;
            color: white;
            font-size: 16px;
        }
        button {
            padding: 12px 20px;
            border: none;
            border-radius: 4px;
            font-size: 16px;
            font-weight: bold;
            cursor: pointer;
        }
        #send-btn {
            background-color: #4CAF50;
            color: white;
        }
        #sos-btn {
            background-color: #d32f2f;
            color: white;
            width: 100%;
            padding: 20px;
            font-size: 20px;
            margin-top: 10px;
        }
        .bottom-section {
            padding: 10px 15px 15px 15px;
            background-color: #1e1e1e;
        }
    </style>
</head>
<body>

    <header>SARLink Emergency Net</header>

    <div id="chat-container">
        <!-- Messages will appear here -->
    </div>

    <div id="input-container">
        <input type="text" id="msg-input" placeholder="Enter message..." />
        <button id="send-btn">Send</button>
    </div>

    <div class="bottom-section">
        <button id="sos-btn">🚨 SOS 🚨</button>
    </div>

    <script>
        let currentLat = 0.0;
        let currentLon = 0.0;

        function updateLocation() {
            if (navigator.geolocation) {
                navigator.geolocation.getCurrentPosition(
                    (position) => {
                        currentLat = position.coords.latitude;
                        currentLon = position.coords.longitude;
                    },
                    (error) => {
                        console.error("Error getting location: ", error);
                    }
                );
            }
        }

        // Try to get location on load
        updateLocation();

        async function sendMessage(text, isSOS) {
            updateLocation(); // Refresh location right before sending

            const payload = {
                text: text,
                lat: currentLat,
                lon: currentLon,
                isSOS: isSOS
            };

            try {
                await fetch('/api/send', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json'
                    },
                    body: JSON.stringify(payload)
                });

                if (!isSOS) {
                    document.getElementById('msg-input').value = '';
                }
            } catch (err) {
                console.error("Failed to send message: ", err);
            }
        }

        document.getElementById('send-btn').addEventListener('click', () => {
            const text = document.getElementById('msg-input').value.trim();
            if (text) {
                sendMessage(text, false);
            }
        });

        document.getElementById('sos-btn').addEventListener('click', () => {
            if (confirm("Are you sure you want to send an SOS alert?")) {
                sendMessage("SOS!", true);
            }
        });

        async function fetchMessages() {
            try {
                const response = await fetch('/api/messages');
                const messages = await response.json();

                const container = document.getElementById('chat-container');
                container.innerHTML = '';

                messages.forEach(msg => {
                    const div = document.createElement('div');
                    div.className = 'message';

                    if (msg.sender === "Me") {
                        div.classList.add('sent');
                    } else {
                        div.classList.add('received');
                    }

                    const sender = document.createElement('div');
                    sender.className = 'sender';
                    sender.textContent = msg.sender;

                    const text = document.createElement('div');
                    text.textContent = msg.text;

                    div.appendChild(sender);
                    div.appendChild(text);
                    container.appendChild(div);
                });

                // Auto scroll to bottom
                container.scrollTop = container.scrollHeight;
            } catch (err) {
                console.error("Failed to fetch messages: ", err);
            }
        }

        // Poll for new messages every 3 seconds
        setInterval(fetchMessages, 3000);
        fetchMessages();
    </script>

</body>
</html>
)rawliteral";

#endif // INDEX_HTML_H
