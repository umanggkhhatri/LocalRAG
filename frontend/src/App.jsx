import { useState, useRef, useEffect, useCallback } from 'react'
import './App.css'

const API = 'http://localhost:8080'

const SUGGESTIONS = [
  '📌 What is the main conclusion?',
  '📊 Summarize the key findings',
  '🔍 What methods were used?',
  '📅 What are the key dates mentioned?',
]

function formatFileSize(bytes) {
  if (bytes < 1024) return `${bytes} B`
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`
  return `${(bytes / (1024 * 1024)).toFixed(1)} MB`
}

export default function App() {
  const [docs, setDocs] = useState([])
  const [messages, setMessages] = useState([])
  const [query, setQuery] = useState('')
  const [isLoading, setIsLoading] = useState(false)
  const [isDragging, setIsDragging] = useState(false)
  const [uploadStatus, setUploadStatus] = useState(null) // { type: 'success'|'error', text }
  const [uploadProgress, setUploadProgress] = useState(null) // 0-100
  const [backendOnline, setBackendOnline] = useState(false)
  const [selectedFile, setSelectedFile] = useState(null)

  const messagesEndRef = useRef(null)
  const fileInputRef = useRef(null)
  const textareaRef = useRef(null)

  // ── scroll to bottom on new messages ──
  useEffect(() => {
    messagesEndRef.current?.scrollIntoView({ behavior: 'smooth' })
  }, [messages, isLoading])

  // ── auto-resize textarea ──
  useEffect(() => {
    const ta = textareaRef.current
    if (!ta) return
    ta.style.height = 'auto'
    ta.style.height = Math.min(ta.scrollHeight, 120) + 'px'
  }, [query])

  // ── backend health check ──
  useEffect(() => {
    const check = () => {
      fetch(`${API}/query`, { method: 'OPTIONS' })
        .then(() => setBackendOnline(true))
        .catch(() => setBackendOnline(false))
    }
    check()
    const id = setInterval(check, 8000)
    return () => clearInterval(id)
  }, [])

  // ── drag & drop ──
  const onDragOver = useCallback((e) => { e.preventDefault(); setIsDragging(true) }, [])
  const onDragLeave = useCallback(() => setIsDragging(false), [])
  const onDrop = useCallback((e) => {
    e.preventDefault()
    setIsDragging(false)
    const file = e.dataTransfer.files[0]
    if (file?.type === 'application/pdf') {
      setSelectedFile(file)
      setUploadStatus(null)
    } else {
      setUploadStatus({ type: 'error', text: 'Only PDF files are supported.' })
    }
  }, [])

  const onFileChange = (e) => {
    const file = e.target.files[0]
    if (file) { setSelectedFile(file); setUploadStatus(null) }
    e.target.value = ''
  }

  // ── upload ──
  const handleUpload = async () => {
    if (!selectedFile) return
    if (!backendOnline) {
      setUploadStatus({ type: 'error', text: '⚠️ Backend is offline. Run ./build/LocalRAG first.' })
      return
    }

    const formData = new FormData()
    formData.append('file', selectedFile)

    const docId = Date.now().toString()
    setDocs(prev => [...prev, {
      id: docId,
      name: selectedFile.name,
      size: selectedFile.size,
      status: 'loading',
      chunks: null,
    }])
    setSelectedFile(null)
    setUploadProgress(10)
    setUploadStatus(null)

    // Fake smooth progress while waiting
    const progressInterval = setInterval(() => {
      setUploadProgress(p => p < 85 ? p + 8 : p)
    }, 300)

    try {
      const res = await fetch(`${API}/upload`, { method: 'POST', body: formData })
      clearInterval(progressInterval)
      setUploadProgress(100)
      const data = await res.json()
      if (!res.ok) throw new Error(data.error || 'Upload failed')
      setDocs(prev => prev.map(d => d.id === docId
        ? { ...d, status: 'ready', chunks: data.chunks_processed }
        : d
      ))
      setUploadStatus({ type: 'success', text: `✓ "${data.chunks_processed}" chunks indexed from ${selectedFile?.name ?? 'document'}` })
    } catch (err) {
      clearInterval(progressInterval)
      setDocs(prev => prev.filter(d => d.id !== docId))
      setUploadStatus({ type: 'error', text: err.message || 'Upload failed. Is the backend running?' })
    } finally {
      setTimeout(() => setUploadProgress(null), 800)
    }
  }

  // ── query ──
  const handleQuery = async (q) => {
    const text = (q ?? query).trim()
    if (!text || isLoading) return

    if (!backendOnline) {
      setMessages(prev => [...prev,
        { role: 'user', content: text },
        { role: 'assistant', content: '⚠️ The C++ backend is not running. Start it with:\n\n  ./build/LocalRAG\n\nfrom the project root, then try again.', sources: [], isError: true },
      ])
      setQuery('')
      return
    }

    setQuery('')
    setMessages(prev => [...prev, { role: 'user', content: text }])
    setIsLoading(true)
    try {
      const res = await fetch(`${API}/query`, {
        method: 'POST',
        headers: { 'Content-Type': 'application/json' },
        body: JSON.stringify({ query: text }),
      })
      const data = await res.json()
      if (!res.ok) throw new Error(data.error || 'Query failed')
      setMessages(prev => [...prev, {
        role: 'assistant',
        content: data.answer,
        sources: data.sources ?? [],
      }])
    } catch (err) {
      const msg = err.message === 'Failed to fetch'
        ? 'Could not reach the backend. Make sure ./build/LocalRAG is running on port 8080.'
        : err.message
      setMessages(prev => [...prev, {
        role: 'assistant',
        content: `⚠️ ${msg}`,
        sources: [],
        isError: true,
      }])
      setBackendOnline(false)
    } finally {
      setIsLoading(false)
    }
  }

  const onKeyDown = (e) => {
    if (e.key === 'Enter' && !e.shiftKey) { e.preventDefault(); handleQuery() }
  }

  const hasMessages = messages.length > 0

  return (
    <div className="app">
      {/* ── Header ── */}
      <header className="header">
        <div className="header-logo">
          <div className="logo-icon">🔍</div>
          <div>
            <h1>LocalRAG</h1>
            <div className="header-subtitle">Private · Local · Intelligent</div>
          </div>
        </div>
        <div className="header-spacer" />
        <div className="status-pill">
          <div className={`status-dot${backendOnline ? '' : ' offline'}`} />
          {backendOnline ? 'Backend online' : 'Backend offline'}
        </div>
      </header>

      {/* ── Sidebar ── */}
      <aside className="sidebar">
        <div className="sidebar-section">
          <h2>Upload Document</h2>

          {/* Drop zone */}
          <div
            className={`upload-zone${isDragging ? ' dragging' : ''}`}
            onDragOver={onDragOver}
            onDragLeave={onDragLeave}
            onDrop={onDrop}
            onClick={() => !selectedFile && fileInputRef.current?.click()}
          >
            <input
              ref={fileInputRef}
              type="file"
              accept=".pdf"
              onChange={onFileChange}
              tabIndex={-1}
            />
            <div className="upload-icon">{selectedFile ? '📄' : '📂'}</div>
            {selectedFile ? (
              <>
                <p><strong>{selectedFile.name}</strong></p>
                <p style={{ fontSize: '11px', marginTop: 4 }}>{formatFileSize(selectedFile.size)}</p>
              </>
            ) : (
              <p><strong>Drop PDF here</strong> or click to browse</p>
            )}
          </div>

          {/* Upload button */}
          <button
            className="upload-btn"
            onClick={handleUpload}
            disabled={!selectedFile || uploadProgress !== null}
            id="upload-btn"
          >
            {uploadProgress !== null ? `Uploading… ${uploadProgress}%` : '⬆ Upload & Index'}
          </button>

          {/* Progress bar */}
          {uploadProgress !== null && (
            <div className="upload-progress">
              <div className="progress-bar-track">
                <div className="progress-bar-fill" style={{ width: `${uploadProgress}%` }} />
              </div>
              <div className="progress-label">Processing chunks…</div>
            </div>
          )}

          {/* Toast */}
          {uploadStatus && (
            <div className={`toast ${uploadStatus.type}`}>
              {uploadStatus.text}
            </div>
          )}
        </div>

        {/* Document list */}
        <div className="sidebar-section" style={{ borderBottom: 'none' }}>
          <h2>Indexed Documents ({docs.length})</h2>
        </div>
        <div className="doc-list">
          {docs.length === 0 ? (
            <div className="doc-list-empty">
              <div style={{ fontSize: 32, marginBottom: 8 }}>📭</div>
              <p>No documents yet.<br />Upload a PDF to get started.</p>
            </div>
          ) : (
            docs.map(doc => (
              <div className="doc-item" key={doc.id}>
                <div className="doc-item-icon">📄</div>
                <div className="doc-item-info">
                  <div className="doc-item-name" title={doc.name}>{doc.name}</div>
                  <div className="doc-item-meta">
                    {formatFileSize(doc.size)}
                    {doc.chunks != null && ` · ${doc.chunks} chunks`}
                  </div>
                </div>
                <span className={`doc-item-badge ${doc.status}`}>
                  {doc.status === 'ready' ? '✓ Ready' : '⟳'}
                </span>
              </div>
            ))
          )}
        </div>
      </aside>

      {/* ── Main ── */}
      <main className="main">
        {!hasMessages ? (
          <div className="empty-state">
            <div className="empty-icon">🧠</div>
            <h2>Ask anything about your documents</h2>
            <p>
              Upload a PDF on the left, then ask questions here.
              LocalRAG uses hybrid retrieval (BM25 + FAISS) and a local LLM
              to answer with source citations — all on-device.
            </p>
            <div className="suggestion-chips">
              {SUGGESTIONS.map(s => (
                <button
                  key={s}
                  className="suggestion-chip"
                  onClick={() => handleQuery(s.replace(/^[^ ]+ /, ''))}
                  id={`suggestion-${s.slice(2, 10).replace(/\s/g, '-').toLowerCase()}`}
                >
                  {s}
                </button>
              ))}
            </div>
          </div>
        ) : (
          <div className="messages" id="messages">
            {messages.map((msg, i) => (
              <div key={i} className={`message ${msg.role}`}>
                <div className="msg-avatar">
                  {msg.role === 'user' ? '🧑' : '🤖'}
                </div>
                <div className="msg-body">
                  <div className="msg-bubble" style={msg.isError ? { borderColor: 'var(--red)', color: 'var(--red)' } : {}}>
                    {msg.content}
                  </div>
                  {msg.sources?.length > 0 && (
                    <div className="sources">
                      <span style={{ fontSize: 11, color: 'var(--text3)', marginRight: 2 }}>Sources:</span>
                      {msg.sources.map((s, j) => (
                        <span key={j} className="source-tag">
                          📄 {s.filename ?? 'unknown'}{s.page_num != null ? ` p.${s.page_num + 1}` : ''}
                        </span>
                      ))}
                    </div>
                  )}
                </div>
              </div>
            ))}

            {isLoading && (
              <div className="message assistant">
                <div className="msg-avatar">🤖</div>
                <div className="msg-body">
                  <div className="typing-indicator">
                    <div className="typing-dot" />
                    <div className="typing-dot" />
                    <div className="typing-dot" />
                  </div>
                </div>
              </div>
            )}
            <div ref={messagesEndRef} />
          </div>
        )}

        {/* ── Input bar ── */}
        <div className="input-bar">
          <div className="input-wrap">
            <textarea
              ref={textareaRef}
              className="query-input"
              id="query-input"
              placeholder={docs.length === 0 ? 'Upload a document first…' : 'Ask a question about your documents…'}
              value={query}
              onChange={e => setQuery(e.target.value)}
              onKeyDown={onKeyDown}
              rows={1}
              disabled={isLoading}
            />
            <button
              className="send-btn"
              id="send-btn"
              onClick={() => handleQuery()}
              disabled={!query.trim() || isLoading}
              aria-label="Send message"
            >
              ➤
            </button>
          </div>
        </div>
        <div className="input-hint">
          Press <kbd style={{ background: 'var(--surface3)', padding: '1px 5px', borderRadius: 4, fontSize: 11 }}>Enter</kbd> to send · <kbd style={{ background: 'var(--surface3)', padding: '1px 5px', borderRadius: 4, fontSize: 11 }}>Shift+Enter</kbd> for new line
        </div>
      </main>
    </div>
  )
}
