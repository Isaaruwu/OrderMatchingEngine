import { useEffect, useRef, useState, useCallback } from "react";
import { WebSocketService } from "./WebSocketService.ts";

export type OrderBookData = {
  bids: Array<{ price: number; quantity: number }>;
  asks: Array<{ price: number; quantity: number }>;
};

export type OrderBookRow = {
  id: number;
  bidQuantity: number;
  bidPrice: number;
  askQuantity: number;
  askPrice: number;
};

export type OrderData = {
  type: "order";
  symbol: string;
  id: number;
  orderType: string;
  side: string;
  quantity: number;
  price: number;
  total: number;
  timestamp: string;
};

export type TradeResult = {
  id: number;
  quantity: number;
  price: number;
//   total: number;
//   timestamp: string;
//   status: string;
};

export type WebSocketMessage = OrderBookData | TradeResult | { error: string };

export function useOrderBookSubscription(wsUrl?: string) {
  const defaultWsUrl = process.env.REACT_APP_ORDERBOOK_WS_URL || 'ws://localhost:80/orderbook';
  const urlToUse = wsUrl || defaultWsUrl;
  const [rows, setRows] = useState<OrderBookRow[]>([]);
  const [isConnected, setIsConnected] = useState(false);
  const [trades, setTrades] = useState<TradeResult[]>([]);
  const [lastError, setLastError] = useState<string | null>(null);
  const serviceRef = useRef<WebSocketService<WebSocketMessage> | null>(null);
  const idRef = useRef(0);

  const subscribe = useCallback((symbol?: string) => {
    if (serviceRef.current) {
      serviceRef.current.disconnect();
    }

    const service = new WebSocketService<WebSocketMessage>(
      urlToUse,
      (incoming) => {
        if ('bids' in incoming && 'asks' in incoming) {
          const orderBookData = incoming as OrderBookData;
          setRows((prev) => {
            const { bids, asks } = orderBookData;
            const newRows: OrderBookRow[] = [];
            
            const maxLength = Math.max(bids.length, asks.length);
            
            for (let i = 0; i < maxLength; i++) {
              const bid = bids[i];
              const ask = asks[i];
              
              newRows.push({
                id: idRef.current++,
                bidPrice: bid?.price || 0,
                bidQuantity: bid?.quantity || 0,
                askPrice: ask?.price || 0,
                askQuantity: ask?.quantity || 0,
              });
            }

            return newRows.slice(0, 50);
          });
        }

        if ('trades' in incoming) {
          const tradesArray = (incoming as { trades: TradeResult[] }).trades;
          const newTrades: TradeResult[] = [];

          for (const trade of tradesArray) {
            newTrades.push(trade as TradeResult);
          }

          setTrades(newTrades);
        }
      }
    );

    serviceRef.current = service;
    service.connect();
    setIsConnected(true);

    if (symbol) {
      setTimeout(() => {
        if (service.isConnected()) {
          service.send({
            type: "subscribe",
            symbol: symbol
          });
        }
      }, 1000);
    }
  }, [urlToUse]);

  const sendOrder = useCallback((orderData: OrderData) => {
    if (serviceRef.current && serviceRef.current.isConnected()) {
      setLastError(null);
      serviceRef.current.send(orderData);
      return true;
    } else {
      setLastError("WebSocket is not connected. Cannot send order.");
      return false;
    }
  }, []);

  const unsubscribe = useCallback(() => {
    if (serviceRef.current) {
      serviceRef.current.disconnect();
      serviceRef.current = null;
      setIsConnected(false);
      setRows([]);
      setTrades([]);
      setLastError(null);
    }
  }, []);

  useEffect(() => {
    return () => {
      if (serviceRef.current) {
        serviceRef.current.disconnect();
      }
    };
  }, []);

  return {
    rows,
    trades,
    isConnected,
    lastError,
    subscribe,
    unsubscribe,
    sendOrder
  };
}
