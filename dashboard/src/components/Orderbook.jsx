import { DataGridPro } from "@mui/x-data-grid-pro";
import { useEffect } from "react";
import { Box, Typography, CircularProgress } from "@mui/material";
import { useOrderBookSubscription } from "../services/useOrderbook.ts";

const Orderbook = ({ symbol }) => {
  const { rows, isConnected, subscribe, unsubscribe } = useOrderBookSubscription();
    
    useEffect(() => {
      if (symbol) {
        subscribe(symbol);
      }
      
      return () => {
        unsubscribe();
      };
    }, [subscribe, unsubscribe, symbol]);

  // Custom loading overlay component
  const CustomLoadingOverlay = () => (
    <Box
      sx={{
        display: 'flex',
        flexDirection: 'column',
        alignItems: 'center',
        justifyContent: 'center',
        height: '100%',
        gap: 2,
      }}
    >
      <CircularProgress />
      <Typography variant="body2" color="text.secondary">
        {!isConnected ? 'Connecting to orderbook...' : 'Loading orderbook data...'}
      </Typography>
    </Box>
  );
  
    const columns = [
      { field: "bidQuantity", headerName: "Quantity", flex: 1 },
      { field: "bidPrice", headerName: "Price", flex: 1 },
      { field: "askQuantity", headerName: "Quantity", flex: 1 },
      { field: "askPrice", headerName: "Price", flex: 1 },
    ];
  
    const columnGroupingModel = [
      {
        groupId: "bids",
        headerName: "Bids",
        children: [{ field: "bidQuantity" }, { field: "bidPrice" }],
      },
      {
        groupId: "asks",
        headerName: "Asks",
        children: [{ field: "askQuantity" }, { field: "askPrice" }],
      },
    ];

  return (
    <Box sx={{ height: 900, width: 1000 }}>
      <DataGridPro
          rows={rows.length > 0 ? rows : []}
          columns={columns}
          columnGroupingModel={columnGroupingModel}
          loading={!isConnected || rows.length === 0}
          slots={{
            loadingOverlay: CustomLoadingOverlay,
          }}
          slotProps={{
            loadingOverlay: {
              variant: 'linear-progress',
              noRowsVariant: 'skeleton',
            },
          }}
          initialState={{
            loading: true,
          }}
      />
    </Box>
  );
};

export default Orderbook;