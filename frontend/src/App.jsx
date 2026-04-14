import { useEffect, useState, useRef } from 'react'
import io from 'socket.io-client'
import { Thermometer, Wind, Droplets, Activity, Flame, ShieldAlert, Cpu, ActivitySquare, Database, AlertTriangle, Weight, Vibrate, Gauge } from 'lucide-react'
import { AreaChart, Area, XAxis, YAxis, Tooltip, ResponsiveContainer, Legend } from 'recharts'
import './index.css'

const socket = io('http://localhost:4000')

function App() {
  const [sensorData, setSensorData] = useState({
    temperature: 0,
    humidity: 0,
    mq135: 0,
    mq9: 0,
    flame: 0,
    force: 0,
    vibration: 0,
    weight: 0,
    moisture: 0,
    fan: false,
    status: 'SAFE',
    source: 'simulation'
  })

  const [history, setHistory] = useState([])
  const [activeTab, setActiveTab] = useState('command-center')
  const [isPaused, setIsPaused] = useState(false)
  const [lastUpdate, setLastUpdate] = useState(new Date())

  // Web Audio API buzzer refs
  const audioCtxRef = useRef(null)
  const oscillatorRef = useRef(null)
  const gainRef = useRef(null)

  useEffect(() => {
    socket.on('sensor_data', (data) => {
      if (!isPaused) {
        setSensorData(data)
        setLastUpdate(new Date())
        setHistory(prev => {
          const newHistory = [...prev, { time: new Date().toLocaleTimeString([], { hour: '2-digit', minute: '2-digit', second: '2-digit' }), ...data }]
          if (newHistory.length > 20) newHistory.shift()
          return newHistory
        })
      }
    })

    return () => {
      socket.off('sensor_data')
    }
  }, [isPaused])

  // Browser buzzer alarm — plays a pulsing tone when CRITICAL
  useEffect(() => {
    const isCritical = sensorData.status === 'CRITICAL'

    if (isCritical && !oscillatorRef.current) {
      try {
        const ctx = new (window.AudioContext || window.webkitAudioContext)()
        const osc = ctx.createOscillator()
        const gain = ctx.createGain()

        osc.type = 'square'
        osc.frequency.setValueAtTime(800, ctx.currentTime)
        gain.gain.setValueAtTime(0.15, ctx.currentTime)

        // Create a pulsing effect (beep-beep-beep)
        const now = ctx.currentTime
        for (let i = 0; i < 100; i++) {
          gain.gain.setValueAtTime(0.15, now + i * 0.6)
          gain.gain.setValueAtTime(0, now + i * 0.6 + 0.3)
        }

        osc.connect(gain)
        gain.connect(ctx.destination)
        osc.start()

        audioCtxRef.current = ctx
        oscillatorRef.current = osc
        gainRef.current = gain
      } catch (e) {
        console.warn('Web Audio API not available:', e)
      }
    }

    if (!isCritical && oscillatorRef.current) {
      try {
        oscillatorRef.current.stop()
        audioCtxRef.current.close()
      } catch (e) { /* ignore */ }
      oscillatorRef.current = null
      audioCtxRef.current = null
      gainRef.current = null
    }
  }, [sensorData.status])

  const getCardStatusClass = (key, value) => {
    if (sensorData.status === 'CRITICAL') {
        if (key === 'flame' && value > 0) return 'critical'
        if (key === 'temperature' && value > 35) return 'critical'
        if (key === 'humidity' && value > 75) return 'critical'
        if (key === 'mq135' && value > 600) return 'critical'
        if (key === 'mq9' && value > 600) return 'critical'
    }
    if (sensorData.status === 'WARNING' || sensorData.status === 'CRITICAL') {
        if (key === 'temperature' && value >= 25 && value <= 35) return 'warning'
        if (key === 'humidity' && value >= 60 && value <= 75) return 'warning'
        if (key === 'mq135' && value > 300) return 'warning'
        if (key === 'mq9' && value > 300) return 'warning'
        if (key === 'force' && value > 80) return 'warning'
        if (key === 'vibration' && value > 0) return 'warning'
        if (key === 'weight' && value < 20) return 'warning'
        if (key === 'moisture' && value > 60 && value <= 80) return 'warning'
    }
    return ''
  }

  const handleAbort = () => {
    setHistory([])
    setSensorData({
      temperature: 0, humidity: 0, mq135: 0, mq9: 0, flame: 0, force: 0, vibration: 0, weight: 0, moisture: 0, fan: false, status: 'SAFE', source: 'simulation'
    })
  }

  const isSystemCritical = sensorData.status === 'CRITICAL';
  const isSystemWarning = sensorData.status === 'WARNING';
  const isDynamicAlert = isSystemCritical || isSystemWarning;

  return (
    <>
      <div className="sidebar">
        <div className="sidebar-brand">
          GRAINAGE SYSTEM
          <div className="brand-subtitle">IOT SURVEILLANCE MODULE</div>
        </div>
        
        <div className={`nav-item ${activeTab === 'command-center' ? 'active' : ''}`} onClick={() => setActiveTab('command-center')}>
          <Activity size={18} /> Command Center
        </div>
        <div className={`nav-item ${activeTab === 'archives' ? 'active' : ''}`} onClick={() => setActiveTab('archives')}>
          <Database size={18} /> Data Archives
        </div>
      </div>

      <div className="main-content">
        {isDynamicAlert && (
          <div className="critical-banner" style={{
             backgroundColor: isSystemCritical ? 'rgba(239, 68, 68, 0.15)' : 'rgba(245, 158, 11, 0.15)',
             borderColor: isSystemCritical ? 'rgba(239, 68, 68, 0.4)' : 'rgba(245, 158, 11, 0.4)',
             color: isSystemCritical ? '#fca5a5' : '#fcd34d'
          }}>
            {isSystemCritical ? <ShieldAlert size={20} /> : <AlertTriangle size={20} />}
            {isSystemCritical ? "SYSTEM CRITICAL ALERT DETECTED! THRESHOLDS BREACHED." : "SYSTEM WARNING: ANOMALOUS SENSOR READINGS."}
          </div>
        )}

        {activeTab === 'command-center' ? (
          <>
            <div className="top-panels">
              <div className="panel welcome-panel">
                <h1>Welcome to Nexus</h1>
                <p>Your environment is continuously monitored. Optimize your surroundings for deep focus operations and ensure grain safety protocols are intact.</p>
                <div className="system-status-row">
                  <div className="status-indicator">
                    <div className={`dot ${sensorData.status === 'CRITICAL' ? 'red' : 'green'}`}></div> 
                    NETWORK ONLINE
                  </div>
                  <div className="status-indicator">
                    <div className="dot blue"></div> 
                    {sensorData.source === 'simulation' ? '1' : '0'} ACTIVE RELAYS
                  </div>
                </div>
              </div>

              <div className="panel actuators-panel">
                <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1.5rem' }}>
                  <h3>Actuators</h3>
                  <Cpu size={16} color="#10b981" />
                </div>
                
                <div className="hardware-box">
                    <div className="hw-item">
                        <div className={`hw-led ${sensorData.status !== 'CRITICAL' ? 'green-on' : ''}`}></div>
                        SYS GREEN
                    </div>
                    <div className="hw-item">
                        <div className={`hw-led ${(sensorData.status === 'CRITICAL' || sensorData.status === 'WARNING') ? 'red-on' : ''}`}></div>
                        SYS RED
                    </div>
                    <div className="hw-item">
                        <div className={`hw-led ${sensorData.status === 'CRITICAL' ? 'buzzer-on' : ''}`}></div>
                        BUZZER
                    </div>
                    <div className="hw-item">
                        <div className={`hw-led ${sensorData.fan ? 'blue-on' : ''}`} style={{ boxShadow: sensorData.fan ? '0 0 15px #38bdf8' : '', background: sensorData.fan ? '#38bdf8' : '#333', borderColor: sensorData.fan ? '#7dd3fc' : '#222' }}></div>
                        FAN
                    </div>
                </div>
              </div>

              <div className="panel mission-control">
                <div style={{ display: 'flex', justifyContent: 'space-between', alignItems: 'center', marginBottom: '1.5rem' }}>
                  <h3>Mission Control</h3>
                  <ActivitySquare size={16} color="#38bdf8" />
                </div>
                
                <div className="mc-buttons">
                  <button className="btn btn-primary" onClick={() => setIsPaused(false)}>
                    ▶ RESUME SYSTEM
                  </button>
                  <div className="btn-row">
                    <button className="btn btn-outline" onClick={() => setIsPaused(true)}>
                      {isPaused ? "⏸ PAUSED" : "⏸ PAUSE"}
                    </button>
                    <button className="btn btn-danger-outline" onClick={handleAbort}>⏏ ABORT</button>
                  </div>
                </div>
              </div>
            </div>

            <div className="sensors-row">
              {/* Temperature */}
              <div className={`sensor-box ${getCardStatusClass('temperature', sensorData.temperature) || 'active'}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#38bdf8' }}><Thermometer size={18} /></div>
                  <div className="sensor-mini-val">{lastUpdate.toLocaleTimeString([], { minute: '2-digit', second: '2-digit' })}</div>
                </div>
                <div className="sensor-label">Temperature</div>
                <div className="sensor-reading">
                  {sensorData.temperature.toFixed(1)} <span className="sensor-unit">°C</span>
                </div>
              </div>

              {/* Air Quality (MQ135) */}
              <div className={`sensor-box ${getCardStatusClass('mq135', sensorData.mq135)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#c084fc' }}><Wind size={18} /></div>
                  <div className="sensor-mini-val">MQ135</div>
                </div>
                <div className="sensor-label">Air Quality</div>
                <div className="sensor-reading">
                  {sensorData.mq135} <span className="sensor-unit">INDEX</span>
                </div>
              </div>

              {/* Combustible Gas (MQ9) */}
              <div className={`sensor-box ${getCardStatusClass('mq9', sensorData.mq9)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#fb923c' }}><Gauge size={18} /></div>
                  <div className="sensor-mini-val">MQ9</div>
                </div>
                <div className="sensor-label">Combustible Gas</div>
                <div className="sensor-reading">
                  {sensorData.mq9} <span className="sensor-unit">INDEX</span>
                </div>
              </div>

              {/* Humidity */}
              <div className={`sensor-box ${getCardStatusClass('humidity', sensorData.humidity)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#38bdf8' }}><Droplets size={18} /></div>
                  <div className="sensor-mini-val">HT</div>
                </div>
                <div className="sensor-label">Humidity</div>
                <div className="sensor-reading">
                  {sensorData.humidity.toFixed(1)} <span className="sensor-unit">%</span>
                </div>
              </div>

              {/* Force (FSR) */}
              <div className={`sensor-box ${getCardStatusClass('force', sensorData.force)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#10b981' }}><Activity size={18} /></div>
                  <div className="sensor-mini-val">FSR</div>
                </div>
                <div className="sensor-label">Force Pressure</div>
                <div className="sensor-reading">
                  {sensorData.force} <span className="sensor-unit">N</span>
                </div>
              </div>

              {/* Weight (Load Cell) */}
              <div className={`sensor-box ${getCardStatusClass('weight', sensorData.weight)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#a78bfa' }}><Weight size={18} /></div>
                  <div className="sensor-mini-val">LOAD</div>
                </div>
                <div className="sensor-label">Grain Weight</div>
                <div className="sensor-reading">
                  {sensorData.weight} <span className="sensor-unit">Kg</span>
                </div>
              </div>

              {/* Vibration */}
              <div className={`sensor-box ${getCardStatusClass('vibration', sensorData.vibration)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#f472b6' }}><Vibrate size={18} /></div>
                  <div className="sensor-mini-val">BTN</div>
                </div>
                <div className="sensor-label">Vibration</div>
                <div className="sensor-reading">
                  {sensorData.vibration ? 'DETECT' : 'NONE'} <span className="sensor-unit"></span>
                </div>
              </div>

              {/* Flame */}
              <div className={`sensor-box ${getCardStatusClass('flame', sensorData.flame)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#f59e0b' }}><Flame size={18} /></div>
                  <div className="sensor-mini-val">IR</div>
                </div>
                <div className="sensor-label">Flame Detect</div>
                <div className="sensor-reading">
                  {sensorData.flame ? 'DETECT' : 'SAFE'} <span className="sensor-unit"></span>
                </div>
              </div>

              {/* Moisture */}
              <div className={`sensor-box ${getCardStatusClass('moisture', sensorData.moisture)}`}>
                <div className="sensor-top">
                  <div className="sensor-icon-wrap" style={{ color: '#10b981' }}><Droplets size={18} /></div>
                  <div className="sensor-mini-val">SOIL</div>
                </div>
                <div className="sensor-label">Moisture</div>
                <div className="sensor-reading">
                  {sensorData.moisture} <span className="sensor-unit">%</span>
                </div>
              </div>
            </div>

            <div className="telemetry-panel">
              <div className="telemetry-header">
                <div>
                  <div className="telemetry-title">
                    <ActivitySquare size={20} color="#38bdf8"/>
                    <h2>Telemetry Stream</h2>
                  </div>
                  <div className="telemetry-subtitle">Real-time Environmental Data (Multi-Parameter)</div>
                </div>
                <div className="live-badge">{isPaused ? "PAUSED" : "LIVE"}</div>
              </div>
              <div className="chart-container">
                <ResponsiveContainer width="100%" height={240}>
                  <AreaChart data={history} margin={{ top: 10, right: 30, left: -20, bottom: 0 }}>
                    <defs>
                      <linearGradient id="colorTemp" x1="0" y1="0" x2="0" y2="1">
                        <stop offset="5%" stopColor="#f59e0b" stopOpacity={0.8}/>
                        <stop offset="95%" stopColor="#f59e0b" stopOpacity={0}/>
                      </linearGradient>
                      <linearGradient id="colorHum" x1="0" y1="0" x2="0" y2="1">
                        <stop offset="5%" stopColor="#38bdf8" stopOpacity={0.8}/>
                        <stop offset="95%" stopColor="#38bdf8" stopOpacity={0}/>
                      </linearGradient>
                      <linearGradient id="colorGas" x1="0" y1="0" x2="0" y2="1">
                        <stop offset="5%" stopColor="#c084fc" stopOpacity={0.8}/>
                        <stop offset="95%" stopColor="#c084fc" stopOpacity={0}/>
                      </linearGradient>
                      <linearGradient id="colorMoisture" x1="0" y1="0" x2="0" y2="1">
                        <stop offset="5%" stopColor="#10b981" stopOpacity={0.8}/>
                        <stop offset="95%" stopColor="#10b981" stopOpacity={0}/>
                      </linearGradient>
                    </defs>
                    <XAxis dataKey="time" stroke="#415780" fontSize={10} tickMargin={10} />
                    <YAxis stroke="#415780" fontSize={10} />
                    <Tooltip contentStyle={{ backgroundColor: '#1a2131', border: 'none', borderRadius: '8px', color: '#fff' }} />
                    <Legend verticalAlign="top" height={36} iconType="circle" wrapperStyle={{ fontSize: '12px' }}/>
                    <Area type="monotone" name="Temperature (°C)" dataKey="temperature" stroke="#f59e0b" strokeWidth={2} fillOpacity={1} fill="url(#colorTemp)" />
                    <Area type="monotone" name="Humidity (%)" dataKey="humidity" stroke="#38bdf8" strokeWidth={2} fillOpacity={1} fill="url(#colorHum)" />
                    <Area type="monotone" name="Air Quality (MQ135)" dataKey="mq135" stroke="#c084fc" strokeWidth={2} fillOpacity={1} fill="url(#colorGas)" />
                    <Area type="monotone" name="Moisture (%)" dataKey="moisture" stroke="#10b981" strokeWidth={2} fillOpacity={1} fill="url(#colorMoisture)" />
                  </AreaChart>
                </ResponsiveContainer>
              </div>
            </div>
          </>
        ) : (
          <div className="panel">
            <h2>Data Archives</h2>
            <p style={{ color: '#94a3b8', fontSize: '0.9rem', marginBottom: '1.5rem' }}>Historical stream captures from the live feed.</p>
            <div className="archives-table-container">
              <table className="archives-table">
                <thead>
                  <tr>
                    <th>Time</th>
                    <th>Status</th>
                    <th>Temp (°C)</th>
                    <th>Humidity (%)</th>
                    <th>Moisture (%)</th>
                    <th>MQ135</th>
                    <th>MQ9</th>
                    <th>Force</th>
                    <th>Weight</th>
                    <th>Vibration</th>
                    <th>Flame</th>
                    <th>Fan</th>
                  </tr>
                </thead>
                <tbody>
                  {[...history].reverse().map((row, i) => (
                    <tr key={i}>
                      <td>{row.time}</td>
                      <td><span className={`tag ${row.status}`}>{row.status}</span></td>
                      <td>{row.temperature?.toFixed(1)}</td>
                      <td>{row.humidity?.toFixed(1)}</td>
                      <td>{row.moisture}</td>
                      <td>{row.mq135}</td>
                      <td>{row.mq9}</td>
                      <td>{row.force}</td>
                      <td>{row.weight}</td>
                      <td>{row.vibration ? "YES" : "NO"}</td>
                      <td>{row.flame ? "DETECTED" : "SAFE"}</td>
                      <td>{row.fan ? "ON" : "OFF"}</td>
                    </tr>
                  ))}
                  {history.length === 0 && (
                    <tr>
                      <td colSpan="12" style={{ textAlign: 'center', padding: '2rem', color: '#64748b' }}>No data archived yet. Ensure system is tracking.</td>
                    </tr>
                  )}
                </tbody>
              </table>
            </div>
          </div>
        )}
      </div>
    </>
  )
}

export default App
