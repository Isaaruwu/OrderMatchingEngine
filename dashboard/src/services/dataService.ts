import axios from 'axios';

export class BinanceService {
  private static readonly BASE_URL = process.env.REACT_APP_BINANCE_BASE_URL;

  static async getCurrentPrice(symbol: string): Promise<number> {
    try {
      const url = `${this.BASE_URL}/ticker/price?symbol=${symbol.toUpperCase()}`;
      const response = await axios.get<{ symbol: string; price: string }>(url);
      return parseFloat(response.data.price);
    } catch (error) {
      console.error(`Failed to fetch price for ${symbol}:`, error);
      throw error;
    }
  }

  static async getAllPrices(): Promise<{ symbol: string; price: number }[]> {
    try {
      const url = `${this.BASE_URL}/ticker/price`;
      const response = await axios.get<{ symbol: string; price: string }[]>(url);
      return response.data.map(item => ({
        symbol: item.symbol,
        price: parseFloat(item.price),
      }));
    } catch (error) {
      console.error(`Failed to fetch all prices:`, error);
      throw error;
    }
  }

  static async getAllListedTickers(): Promise<string[]> {
    try {
      const url = `${this.BASE_URL}/exchangeInfo`;
      const response = await axios.get<{ symbols: { symbol: string; status: string }[] }>(url);
      return response.data.symbols
        .filter(s => s.status === 'TRADING')
        .map(s => s.symbol);
    } catch (error) {
      console.error(`Failed to fetch listed tickers:`, error);
      throw error;
    }
  }
}
