export const goHome = () => window.location.assign('/');

export const tokenFromUrl = () => new URLSearchParams(window.location.search).get('token') ?? '';
