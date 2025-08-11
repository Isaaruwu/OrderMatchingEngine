import React, { useState, useEffect } from 'react';
import {
  Autocomplete,
  TextField,
  Box,
  Typography,
  Chip,
  InputAdornment,
  Paper,
  CircularProgress,
  IconButton
} from '@mui/material';
import SearchIcon from '@mui/icons-material/Search';
import RefreshIcon from '@mui/icons-material/Refresh';
import { BinanceService } from "../services/dataService.ts";


const Search = ({ onSymbolSelect, selectedSymbol, placeholder = "Search for stocks or crypto..." }) => {
  const [searchValue, setSearchValue] = useState('');
  const [allSymbols, setAllSymbols] = useState([]);
  const [filteredOptions, setFilteredOptions] = useState([]);
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState(null);

  useEffect(() => {
    const fetchSymbols = async () => {
      try {
        setLoading(true);
        const symbols = await BinanceService.getAllListedTickers();
        
        const symbolObjects = symbols
          .filter(symbol => symbol.endsWith('USDT'))
          .map(symbol => ({
            symbol: symbol,
            name: symbol.replace('USDT', ''),
            category: 'Crypto'
          }))
        
        setAllSymbols(symbolObjects);
        setFilteredOptions(symbolObjects.slice(0, 20));
      } catch (error) {
        console.error('Failed to fetch symbols:', error);
        setError('Failed to load symbols, showing popular symbols');
      } finally {
        setLoading(false);
      }
    };

    fetchSymbols();
  }, []);

  const retryFetchSymbols = async () => {
    setError(null);
    try {
      setLoading(true);
      const symbols = await BinanceService.getAllListedTickers();
      
      const symbolObjects = symbols
        .filter(symbol => symbol.endsWith('USDT'))
        .map(symbol => ({
          symbol: symbol,
          name: symbol.replace('USDT', ''),
          category: 'Crypto'
        }))
        .sort((a, b) => a.symbol.localeCompare(b.symbol));
      
      setAllSymbols(symbolObjects);
      setFilteredOptions(symbolObjects.slice(0, 20));
    } catch (error) {
      console.error('Failed to fetch symbols on retry:', error);
      setError('Failed to load symbols, showing popular symbols');
    } finally {
      setLoading(false);
    }
  };

  // Filter symbols based on search input
  useEffect(() => {
    if (searchValue.trim() === '') {
      setFilteredOptions(allSymbols.slice(0, 20));
    } else {
      const filtered = allSymbols.filter(
        (item) =>
          item.symbol.toLowerCase().includes(searchValue.toLowerCase()) ||
          item.name.toLowerCase().includes(searchValue.toLowerCase())
      );
      setFilteredOptions(filtered.slice(0, 50));
    }
  }, [searchValue, allSymbols]);

  const handleSymbolChange = (event, newValue) => {
    if (newValue && onSymbolSelect) {
      onSymbolSelect(newValue.symbol.toLowerCase());
    }
  };

  const getSelectedOption = () => {
    if (!selectedSymbol) return null;
    return allSymbols.find(
      option => option.symbol.toLowerCase() === selectedSymbol.toLowerCase()
    ) || null;
  };

  return (
    <Box sx={{ width: '100%', maxWidth: 400 }}>
      <Autocomplete
        value={getSelectedOption()}
        onChange={handleSymbolChange}
        inputValue={searchValue}
        onInputChange={(event, newInputValue) => {
          setSearchValue(newInputValue);
        }}
        options={filteredOptions}
        getOptionLabel={(option) => `${option.symbol} - ${option.name}`}
        filterOptions={(options) => options}
        disabled={loading}
        loading={loading}
        renderInput={(params) => (
          <TextField
            {...params}
            placeholder={loading ? "Loading symbols..." : placeholder}
            variant="outlined"
            fullWidth
            disabled={loading}
            InputProps={{
              ...params.InputProps,
              startAdornment: (
                <InputAdornment position="start">
                  {loading ? <CircularProgress size={20} /> : <SearchIcon color="action" />}
                </InputAdornment>
              ),
            }}
            sx={{
              '& .MuiOutlinedInput-root': {
                borderRadius: 2,
                backgroundColor: 'background.paper',
              }
            }}
          />
        )}
        renderOption={(props, option) => (
          <Box
            component="li"
            {...props}
            sx={{
              display: 'flex',
              justifyContent: 'space-between',
              alignItems: 'center',
              py: 1,
              px: 2,
              '&:hover': {
                backgroundColor: 'action.hover',
              }
            }}
          >
            <Box>
              <Typography variant="body1" fontWeight="medium">
                {option.symbol}
              </Typography>
              <Typography variant="body2" color="text.secondary">
                {option.name}
              </Typography>
            </Box>
            <Chip
              label={option.category}
              size="small"
              color="secondary"
              variant="outlined"
            />
          </Box>
        )}
        PaperComponent={(props) => (
          <Paper
            {...props}
            sx={{
              mt: 1,
              border: '1px solid',
              borderColor: 'divider',
              borderRadius: 2,
              boxShadow: 3,
            }}
          />
        )}
        noOptionsText={
          <Box sx={{ py: 2, px: 2, textAlign: 'center' }}>
            {loading ? (
              <Box>
                <CircularProgress size={24} sx={{ mb: 1 }} />
                <Typography variant="body2" color="text.secondary">
                  Loading symbols...
                </Typography>
              </Box>
            ) : error ? (
              <Box>
                <Typography variant="body2" color="error">
                  {error}
                </Typography>
                <Box display="flex" alignItems="center" justifyContent="center" mt={1}>
                  <Typography variant="caption" color="text.secondary" mr={1}>
                    Please try again
                  </Typography>
                  <IconButton size="small" onClick={retryFetchSymbols}>
                    <RefreshIcon fontSize="small" />
                  </IconButton>
                </Box>
              </Box>
            ) : (
              <Box>
                <Typography variant="body2" color="text.secondary">
                  No symbols found for "{searchValue}"
                </Typography>
                <Typography variant="caption" color="text.secondary">
                  Try searching for symbols like BTC, ETH, ADA, etc.
                </Typography>
              </Box>
            )}
          </Box>
        }
        clearOnBlur={false}
        selectOnFocus
        handleHomeEndKeys
      />
    </Box>
  );
};

export default Search;
