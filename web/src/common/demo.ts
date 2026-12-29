/** Opened as a file, or with ?demo: use example settings and never talk to a device */
export const DEMO = location.protocol === "file:" || location.search === "?demo";
