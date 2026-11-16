import axios from 'axios';
export const api = axios.create({ baseURL: import.meta.env.VITE_API_URL || 'http://127.0.0.1:18080/api', timeout: 10000 });
export const errorMessage = error => error.response?.data?.error || 'Cannot reach naval command. Check that the C++ server is running, then try again.';
