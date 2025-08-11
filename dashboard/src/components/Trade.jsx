import React, { useState, useEffect } from 'react';
import {
  Box,
  Typography,
  TextField,
  Button,
  ButtonGroup,
  Paper,
  Grid,
  Divider,
  useTheme,
  InputAdornment,
  Alert,
  Chip,
  Modal,
  Backdrop,
  Fade,
  Table,
  TableBody,
  TableCell,
  TableContainer,
  TableHead,
  TableRow,
  IconButton
} from '@mui/material';
import CloseIcon from '@mui/icons-material/Close';
import RefreshIcon from '@mui/icons-material/Refresh';
import { tokens } from "../theme";
import { useOrderBookSubscription } from "../services/useOrderbook.ts";
import { BinanceService } from "../services/dataService.ts";

const Trade = ({ symbol, onTradeSubmit }) => {
  const theme = useTheme();
  const colors = tokens(theme.palette.mode);
  
  const { trades, isConnected, lastError, subscribe, unsubscribe, sendOrder } = useOrderBookSubscription();
  
  const [tradeType, setTradeType] = useState('buy');
  const [orderType, setOrderType] = useState('market');
  const [timeInForce, setTimeInForce] = useState('gtc');
  const [matchingAlgorithm, setMatchingAlgorithm] = useState('ptm');
  const [quantity, setQuantity] = useState('');
  const [price, setPrice] = useState('');
  const [error, setError] = useState('');
  const [modalOpen, setModalOpen] = useState(false);
  const [tradeResult, setTradeResult] = useState(null);
  const [orderSent, setOrderSent] = useState(false);
  const [pendingTradeData, setPendingTradeData] = useState(null);
  const [currentPrice, setCurrentPrice] = useState(0);
  const [priceLoading, setPriceLoading] = useState(false);

  useEffect(() => {
    if (symbol) {
      subscribe(symbol);
    }
    
    return () => {
      unsubscribe();
    };
  }, [symbol, subscribe, unsubscribe]);


  useEffect(() => {
    if (lastError) {
      setError(lastError);
    }
  }, [lastError]);

  useEffect(() => {
    if (orderSent && pendingTradeData && trades.length > 0) {
      const avgPrice = trades.reduce((sum, trade) => sum + parseFloat(trade.price), 0) / trades.length;
      const totalQty = trades.reduce((sum, trade) => sum + parseFloat(trade.quantity), 0);

      const totalVal = avgPrice * totalQty;

      setTradeResult({
        originalOrder: pendingTradeData,
        executedTrades: trades,
        totalQuantity: totalQty,
        averagePrice: avgPrice,
        totalValue: totalVal
      });

      setModalOpen(true);
      setOrderSent(false);
      setPendingTradeData(null);
    }
  }, [trades, orderSent, pendingTradeData]);

  useEffect(() => {
    const fetchCurrentPrice = async () => {
      if (!symbol) return;
      
      setPriceLoading(true);
      try {
        const price = await BinanceService.getCurrentPrice(symbol);
        setCurrentPrice(price);
      } catch (error) {
        console.error('Failed to fetch current price:', error);
        setError('Failed to fetch current price');
      } finally {
        setPriceLoading(false);
      }
    };

    fetchCurrentPrice();
  }, [symbol]);

  const refreshCurrentPrice = async () => {
    if (!symbol) return;
    
    setPriceLoading(true);
    try {
      const price = await BinanceService.getCurrentPrice(symbol);
      setCurrentPrice(price);
      
      if (orderType === 'market') {
        setPrice(price.toString());
      }
    } catch (error) {
      console.error('Failed to refresh current price:', error);
      setError('Failed to refresh current price');
    } finally {
      setPriceLoading(false);
    }
  };

  const handleTradeTypeChange = (type) => {
    setTradeType(type);
    setError('');
  };

  const handleOrderTypeChange = (type) => {
    setOrderType(type);
    if (type === 'market') {
      refreshCurrentPrice();
    } else {
      setPrice('');
    }
  };

  const handleQuantityChange = (e) => {
    const value = e.target.value;
    setQuantity(value);
  };

  const onCloseModal = () => {
    setTradeResult({
      originalOrder: {},
      executedTrades: [],
      totalQuantity: 0,
      averagePrice: 0,
      totalValue: 0
    });
    setModalOpen(false); 
  };

  const handlePriceChange = (e) => {
    const value = e.target.value;
    setPrice(value);
  };

  const handlePriceFocus = () => {
    if (orderType === 'market') {
      refreshCurrentPrice();
    }
  };

  const validateTrade = () => {
    if (!quantity || parseFloat(quantity) <= 0) {
      setError('Please enter a valid quantity');
      return false;
    }
    if (orderType === 'limit' && (!price || parseFloat(price) <= 0)) {
      setError('Please enter a valid price');
      return false;
    }
    
    return true;
  };

  const handleSubmit = () => {
    setError('');
    if (!validateTrade()) return;

    const tradeData = {
      type: "order",
      symbol,
      id: 1, 
      orderType: orderType,
      side: tradeType,
      quantity: parseFloat(quantity),
      price: orderType === 'limit' ? parseFloat(price) : currentPrice,
      tif: timeInForce,
      strategy: matchingAlgorithm
    };

    const orderSentSuccessfully = sendOrder(tradeData);
    
    if (orderSentSuccessfully) {
      setPendingTradeData(tradeData);
      setOrderSent(true);

      if (onTradeSubmit) {
        onTradeSubmit(tradeData);
      }

      setQuantity('');
      setPrice(orderType === 'market' && currentPrice > 0 ? currentPrice.toString() : '');
      
    } else {
      setError('Failed to send order. Please check connection and try again.');
    }
  };

  return (
    <Paper 
      elevation={3}
      sx={{ 
        p: 3, 
        backgroundColor: colors.primary[400],
        borderRadius: 2
      }}
    >
      <Typography variant="h5" fontWeight="bold" mb={2} color={colors.grey[100]}>
        Trade {symbol.toUpperCase()}
      </Typography>
      
      <Box display="flex" alignItems="center" mb={2}>
        <Chip 
          label={isConnected ? "Connected" : "Disconnected"} 
          color={isConnected ? "success" : "error"}
          size="small"
          variant="outlined"
        />
        {isConnected && trades.length > 0 && (
          <Typography variant="caption" ml={2} color={colors.grey[300]}>
            Last {trades.length} trades received
          </Typography>
        )}
      </Box>

      <Box mb={2}>
        <Box display="flex" justifyContent="space-between" alignItems="center">
          <Typography variant="body2" color={colors.grey[300]}>
            Estimated Current Price
          </Typography>
          <IconButton 
            size="small" 
            onClick={refreshCurrentPrice}
            disabled={priceLoading}
            sx={{ 
              color: colors.grey[300],
              '&:hover': { color: colors.primary[200] }
            }}
          >
            <RefreshIcon fontSize="small" />
          </IconButton>
        </Box>
        <Typography variant="h6" color={colors.greenAccent[400]}>
          {priceLoading ? 'Loading...' : `$${currentPrice.toLocaleString()}`}
        </Typography>
      </Box>

      <Box mb={3}>
        <ButtonGroup fullWidth variant="contained" sx={{ mb: 2 }}>
          <Button
            onClick={() => handleTradeTypeChange('buy')}
            sx={{
              backgroundColor: tradeType === 'buy' ? colors.greenAccent[600] : colors.grey[700],
              color: colors.grey[100],
              '&:hover': {
                backgroundColor: tradeType === 'buy' ? colors.greenAccent[700] : colors.grey[600],
              }
            }}
          >
            Buy
          </Button>
          <Button
            onClick={() => handleTradeTypeChange('sell')}
            sx={{
              backgroundColor: tradeType === 'sell' ? colors.redAccent[600] : colors.grey[700],
              color: colors.grey[100],
              '&:hover': {
                backgroundColor: tradeType === 'sell' ? colors.redAccent[700] : colors.grey[600],
              }
            }}
          >
            Sell
          </Button>
        </ButtonGroup>
      </Box>

      <Box mb={3}>
        <ButtonGroup fullWidth variant="outlined" size="small">
          <Button
            onClick={() => handleOrderTypeChange('market')}
            variant={orderType === 'market' ? 'contained' : 'outlined'}
            sx={{ color: colors.grey[100] }}
          >
            Market
          </Button>
          <Button
            onClick={() => handleOrderTypeChange('limit')}
            variant={orderType === 'limit' ? 'contained' : 'outlined'}
            sx={{ color: colors.grey[100] }}
          >
            Limit
          </Button>
        </ButtonGroup>
      </Box>

      <Box mb={3}>
        <Typography variant="body2" color={colors.grey[300]} mb={1}>
          Time in Force
        </Typography>
        <ButtonGroup fullWidth variant="outlined" size="small">
          <Button
            onClick={() => setTimeInForce('gtc')}
            variant={timeInForce === 'gtc' ? 'contained' : 'outlined'}
            sx={{ 
              color: colors.grey[100],
              backgroundColor: timeInForce === 'gtc' ? colors.primary[200] : 'transparent',
              '&:hover': {
                backgroundColor: timeInForce === 'gtc' ? colors.primary[300] : colors.grey[700]
              }
            }}
          >
            GTC
          </Button>
          <Button
            onClick={() => setTimeInForce('fok')}
            variant={timeInForce === 'fok' ? 'contained' : 'outlined'}
            sx={{ 
              color: colors.grey[100],
              backgroundColor: timeInForce === 'fok' ? colors.primary[200] : 'transparent',
              '&:hover': {
                backgroundColor: timeInForce === 'fok' ? colors.primary[300] : colors.grey[700]
              }
            }}
          >
            FOK
          </Button>
          <Button
            onClick={() => setTimeInForce('ioc')}
            variant={timeInForce === 'ioc' ? 'contained' : 'outlined'}
            sx={{ 
              color: colors.grey[100],
              backgroundColor: timeInForce === 'ioc' ? colors.primary[200] : 'transparent',
              '&:hover': {
                backgroundColor: timeInForce === 'ioc' ? colors.primary[300] : colors.grey[700]
              }
            }}
          >
            IOC
          </Button>
        </ButtonGroup>
        <Box mt={1}>
          <Typography variant="caption" color={colors.grey[400]}>
            {timeInForce === 'gtc' && 'Good Till Canceled - Order remains active until filled or canceled'}
            {timeInForce === 'fok' && 'Fill or Kill - Execute immediately and completely or cancel'}
            {timeInForce === 'ioc' && 'Immediate or Cancel - Execute immediately, cancel any unfilled portion'}
          </Typography>
        </Box>
      </Box>

      <Box mb={3}>
        <Typography variant="body2" color={colors.grey[300]} mb={1}>
          Matching Algorithm
        </Typography>
        <ButtonGroup fullWidth variant="outlined" size="small">
          <Button
            onClick={() => setMatchingAlgorithm('ptm')}
            variant={matchingAlgorithm === 'ptm' ? 'contained' : 'outlined'}
            sx={{ 
              color: colors.grey[100],
              backgroundColor: matchingAlgorithm === 'ptm' ? colors.primary[200] : 'transparent',
              '&:hover': {
                backgroundColor: matchingAlgorithm === 'ptm' ? colors.primary[300] : colors.grey[700]
              }
            }}
          >
            PTM
          </Button>
          <Button
            onClick={() => setMatchingAlgorithm('prorata')}
            variant={matchingAlgorithm === 'prorata' ? 'contained' : 'outlined'}
            sx={{ 
              color: colors.grey[100],
              backgroundColor: matchingAlgorithm === 'prorata' ? colors.primary[200] : 'transparent',
              '&:hover': {
                backgroundColor: matchingAlgorithm === 'prorata' ? colors.primary[300] : colors.grey[700]
              }
            }}
          >
            Pro Rata
          </Button>
        </ButtonGroup>
        <Box mt={1}>
          <Typography variant="caption" color={colors.grey[400]}>
            {matchingAlgorithm === 'ptm' && 'Price-Time Matching - Orders matched by price priority, then time priority'}
            {matchingAlgorithm === 'fifo' && 'First In, First Out - Orders matched strictly by time priority at same price'}
            {matchingAlgorithm === 'pro_rata' && 'Pro Rata - Orders at same price level filled proportionally by size'}
          </Typography>
        </Box>
      </Box>


      <TextField
        fullWidth
        label={orderType === 'market' ? "Estimated Price" : "Price"}
        value={orderType === 'market' ? (currentPrice > 0 ? currentPrice.toString() : '') : price}
        onChange={handlePriceChange}
        onFocus={handlePriceFocus}
        type="number"
        disabled={orderType === 'market'}
        InputProps={{
          endAdornment: <InputAdornment position="end">USDT</InputAdornment>,
          sx: { color: colors.grey[100] }
        }}
        InputLabelProps={{ sx: { color: colors.grey[300] } }}
        sx={{ 
          mb: 2,
          opacity: orderType === 'market' ? 0.6 : 1,
          '& .MuiOutlinedInput-root': {
            '& fieldset': { borderColor: colors.grey[600] },
            '&:hover fieldset': { borderColor: colors.grey[500] },
            '&.Mui-focused fieldset': { borderColor: colors.primary[200] },
          }
        }}
      />


      <TextField
        fullWidth
        label="Quantity"
        value={quantity}
        onChange={handleQuantityChange}
        type="number"
        InputProps={{
          endAdornment: <InputAdornment position="end">{symbol.replace('USDT', '')}</InputAdornment>,
          sx: { color: colors.grey[100] }
        }}
        InputLabelProps={{ sx: { color: colors.grey[300] } }}
        sx={{ 
          mb: 2,
          '& .MuiOutlinedInput-root': {
            '& fieldset': { borderColor: colors.grey[600] },
            '&:hover fieldset': { borderColor: colors.grey[500] },
            '&.Mui-focused fieldset': { borderColor: colors.primary[200] },
          }
        }}
      />

      {error && (
        <Alert severity="error" sx={{ mb: 2, backgroundColor: colors.redAccent[800] }}>
          {error}
        </Alert>
      )}

      <Divider sx={{ mb: 2, backgroundColor: colors.grey[600] }} />


      <Button
        fullWidth
        variant="contained"
        size="large"
        onClick={handleSubmit}
        sx={{
          backgroundColor: tradeType === 'buy' ? colors.greenAccent[600] : colors.redAccent[600],
          color: colors.grey[100],
          fontWeight: 'bold',
          py: 1.5,
          '&:hover': {
            backgroundColor: tradeType === 'buy' ? colors.greenAccent[700] : colors.redAccent[700],
          }
        }}
      >
        {tradeType === 'buy' ? 'Buy' : 'Sell'} {symbol.replace('USDT', '')}
      </Button>
      {trades.length > 0 && (
        <>
          <Divider sx={{ my: 3, backgroundColor: colors.grey[600] }} />
          <Typography variant="h6" fontWeight="bold" mb={2} color={colors.grey[100]}>
            Recent Trades
          </Typography>
          <TableContainer component={Paper} sx={{ backgroundColor: colors.primary[500], maxHeight: 200 }}>
            <Table size="small">
              <TableHead>
                <TableRow>
                  <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Side</TableCell>
                  <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Trade ID</TableCell>
                  <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Quantity</TableCell>
                  <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Price</TableCell>
                  <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Total</TableCell>
                  {/* <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Status</TableCell> */}
                  {/* <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Time</TableCell> */}
                </TableRow>
              </TableHead>
              <TableBody>
                {trades.map((trade) => (
                  <TableRow key={trade.id}>
                    <TableCell>
                      <Chip 
                        label={tradeType.toUpperCase() || 'BUY'} 
                        color={tradeType === 'buy' ? 'success' : 'error'}
                        size="small"
                      />
                    </TableCell>
                    <TableCell sx={{ color: colors.grey[100] }}>
                      #{trade.id}
                    </TableCell>
                    <TableCell sx={{ color: colors.grey[100] }}>
                      {trade.quantity}
                    </TableCell>
                    <TableCell sx={{ color: colors.grey[100] }}>
                      ${trade.price}
                    </TableCell>
                    <TableCell sx={{ color: colors.grey[100] }}>
                      ${(trade.quantity * trade.price).toFixed(2)}
                    </TableCell>
                    {/* <TableCell sx={{ color: colors.grey[100] }}>
                      {trade.status || 'N/A'}
                    </TableCell> */}
                    {/* <TableCell sx={{ color: colors.grey[100] }}>
                      {trade.timestamp ? new Date(trade.timestamp).toLocaleTimeString() : 'N/A'}
                    </TableCell> */}
                  </TableRow>
                ))}
              </TableBody>
            </Table>
          </TableContainer>
        </>
      )}


      <Modal
        aria-labelledby="trade-results-modal"
        aria-describedby="trade-results-description"
        open={modalOpen}
        onClose={() => onCloseModal()}
        closeAfterTransition 
        BackdropComponent={Backdrop}
        BackdropProps={{
          timeout: 500,
        }}
      >
        <Fade in={modalOpen}>
          <Box sx={{
            position: 'absolute',
            top: '50%',
            left: '50%',
            transform: 'translate(-50%, -50%)',
            width: { xs: '90%', sm: '80%', md: '60%' },
            maxWidth: 800,
            bgcolor: colors.primary[400],
            border: `2px solid ${colors.primary[200]}`,
            borderRadius: 2,
            boxShadow: 24,
            p: 4,
            maxHeight: '80vh',
            overflow: 'auto'
          }}>
            <Box display="flex" justifyContent="space-between" alignItems="center" mb={3}>
              <Typography id="trade-results-modal" variant="h4" component="h2" color={colors.grey[100]}>
                Trade Execution Results
              </Typography>
              <IconButton 
                onClick={() => setModalOpen(false)}
                sx={{ color: colors.grey[300] }}
              >
                <CloseIcon />
              </IconButton>
            </Box>

            {tradeResult && (
              <>
                <Paper sx={{ p: 2, mb: 3, backgroundColor: colors.primary[500] }}>
                  <Typography variant="h6" color={colors.grey[100]} mb={2}>
                    Order Summary
                  </Typography>
                  <Grid container spacing={2}>
                    <Grid item xs={6}>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Symbol: <span style={{ color: colors.grey[100] }}>{tradeResult.originalOrder.symbol}</span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Side: <span style={{ color: tradeResult.originalOrder.side === 'buy' ? colors.greenAccent[400] : colors.redAccent[400] }}>
                          {tradeResult.originalOrder.side.toUpperCase()}
                        </span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Order Type: <span style={{ color: colors.grey[100] }}>{tradeResult.originalOrder.orderType.toUpperCase()}</span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Time in Force: <span style={{ color: colors.grey[100] }}>{tradeResult.originalOrder.tif.toUpperCase()}</span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Matching Algorithm: <span style={{ color: colors.grey[100] }}>{tradeResult.originalOrder.strategy.toUpperCase()}</span>
                      </Typography>
                    </Grid>
                    <Grid item xs={6}>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Requested Quantity: <span style={{ color: colors.grey[100] }}>{tradeResult.originalOrder.quantity.toFixed(6)}</span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Executed Quantity: <span style={{ color: colors.greenAccent[400] }}>{tradeResult.totalQuantity.toFixed(6)}</span>
                      </Typography>
                      <Typography variant="body2" color={colors.grey[300]}>
                        Average Price: <span style={{ color: colors.grey[100] }}>${tradeResult.averagePrice.toFixed(2)}</span>
                      </Typography>
                    </Grid>
                  </Grid>
                </Paper>


                <Typography variant="h6" color={colors.grey[100]} mb={2}>
                  Executed Trades
                </Typography>
                <TableContainer component={Paper} sx={{ backgroundColor: colors.primary[500] }}>
                  <Table>
                    <TableHead>
                      <TableRow>
                        <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Trade ID</TableCell>
                        <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Quantity</TableCell>
                        <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Price</TableCell>
                        <TableCell sx={{ color: colors.grey[100], fontWeight: 'bold' }}>Time</TableCell>
                      </TableRow>
                    </TableHead>
                    <TableBody>
                      {trades.map((trade, index) => (
                        <TableRow key={trade.id}>
                          <TableCell sx={{ color: colors.grey[200] }}>
                            #{trade.id}
                          </TableCell>
                          <TableCell sx={{ color: colors.grey[200] }}>
                            {trade.quantity}
                          </TableCell>
                          <TableCell sx={{ color: colors.grey[200] }}>
                            ${trade.price}
                          </TableCell>
                          <TableCell sx={{ color: colors.grey[200] }}>
                            {new Date(trade.timestamp).toLocaleTimeString()}
                          </TableCell>
                        </TableRow>
                      ))}
                    </TableBody>
                  </Table>
                </TableContainer>


                <Paper sx={{ p: 2, mt: 3, backgroundColor: colors.primary[500] }}>
                  <Typography variant="h6" color={colors.grey[100]} mb={1}>
                    Execution Summary
                  </Typography>
                  <Box display="flex" justifyContent="space-between">
                    <Typography variant="body1" color={colors.grey[300]}>
                      Total Executed Value:
                    </Typography>
                    <Typography variant="body1" color={colors.greenAccent[400]} fontWeight="bold">
                      ${tradeResult.totalValue.toFixed(2)}
                    </Typography>
                  </Box>
                  <Box display="flex" justifyContent="space-between">
                    <Typography variant="body1" color={colors.grey[300]}>
                      Fill Rate:
                    </Typography>
                    <Typography variant="body1" color={colors.greenAccent[400]} fontWeight="bold">
                      {((tradeResult.totalQuantity / tradeResult.originalOrder.quantity) * 100).toFixed(1)}%
                    </Typography>
                  </Box>
                </Paper>

                <Box display="flex" justifyContent="center" mt={3}>
                  <Button
                    variant="contained"
                    onClick={() => setModalOpen(false)}
                    sx={{
                      backgroundColor: colors.primary[200],
                      color: colors.grey[100],
                      '&:hover': {
                        backgroundColor: colors.primary[300],
                      }
                    }}
                  >
                    Close
                  </Button>
                </Box>
              </>
            )}
          </Box>
        </Fade>
      </Modal>
    </Paper>
  );
};

export default Trade;
