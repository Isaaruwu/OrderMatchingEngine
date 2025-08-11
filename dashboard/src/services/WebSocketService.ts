export class WebSocketService<T> {
  private socket: WebSocket | null = null;

  constructor(private url: string, private onMessage: (data: T) => void) {}

  connect() {
    this.socket = new WebSocket(this.url);

    this.socket.onmessage = (event) => {
      try {
        const data: T = JSON.parse(event.data);
        this.onMessage(data);
      } catch (e) {
        console.error("WebSocket message parse error:", e);
      }
    };

    this.socket.onclose = () => {
      console.warn("WebSocket closed. Reconnecting...");
      setTimeout(() => this.connect(), 2000);
    };

    this.socket.onerror = (e) => {
      console.error("WebSocket error", e);
      this.socket?.close();
    };

    console.log("WebSocket connected to", this.url);
  }

  send(data: any) {
    if (this.socket?.readyState === WebSocket.OPEN) {
      this.socket.send(JSON.stringify(data));
    } else {
      console.warn("WebSocket is not connected. Cannot send data:", data);
    }
  }

  isConnected(): boolean {
    return this.socket?.readyState === WebSocket.OPEN;
  }

  disconnect() {
    this.socket?.close();
  }
}
