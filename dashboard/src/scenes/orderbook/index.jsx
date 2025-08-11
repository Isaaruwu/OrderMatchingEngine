import { Box } from "@mui/material";
import { useState } from "react";

import Header from "../../components/Header";
import Orderbook from "../../components/Orderbook";
import Trade from "../../components/Trade";
import Search from "../../components/Search";

const OrderBook = () => {
    const [selectedSymbol, setSelectedSymbol] = useState("btcusdt");

    const handleSymbolSelect = (symbol) => {
        setSelectedSymbol(symbol);
    };

    return (
        <Box m="20px">
            <Header 
                title={selectedSymbol.toUpperCase()}
                subtitle={`Live order book`} 
            />
            
            <Box
                display="flex"
                borderRadius="3px"
                sx={{ minWidth: "300px" }}
            >
                <Search 
                    onSymbolSelect={handleSymbolSelect}
                    selectedSymbol={selectedSymbol}
                    placeholder="Search symbols..."
                />
            </Box>

            <Box display="flex" justifyContent="center" p={2} sx={{mt: "20px", height: 900, width: "100%" }}>
                <Box sx={{ mr: 6 }}>
                    <Orderbook symbol={selectedSymbol} />
                </Box>
                <Box sx={{ ml: 6 }}>
                    <Trade symbol={selectedSymbol}/>
                </Box>
            </Box>
        </Box>
    );
};

export default OrderBook;