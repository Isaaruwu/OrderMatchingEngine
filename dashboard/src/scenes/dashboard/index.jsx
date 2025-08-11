import { Box } from "@mui/material";
import Header from "../../components/Header";


const Dashboard = () => {
  return (
    <Box m="20px">
        <Box display="flex" justifyContent="space-between" alignItems="center">
            <Header title="Order Book" subtitle="Welcome to your simulator!" />
        </Box>
    </Box>
  )
}

export default Dashboard;