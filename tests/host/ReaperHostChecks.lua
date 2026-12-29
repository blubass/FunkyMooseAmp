-- Run only in a dedicated -cfgfile .../fm-daw-reaper/reaper.ini instance.
-- Add the development VST3 directory as vstpath_arm64 before launching.
-- Synthetic input.wav must be present in the resource directory. Main output
-- is disconnected. GUI mode clicks are manual/CUA; this script reads host PDC.
local root = reaper.GetResourcePath()
assert(root:match('fm%-daw%-reaper$'), 'Use the isolated test configuration')
local log = assert(io.open(root..'/host-checks.txt', 'a'))
local function record(s) log:write(s..'\n'); log:flush() end
record('REAPER '..reaper.GetAppVersion())
-- This directory contains only disposable test projects/tracks.
while reaper.CountTracks(0)>0 do reaper.DeleteTrack(reaper.GetTrack(0,0)) end
reaper.InsertTrackAtIndex(0,false)
local t=reaper.GetTrack(0,0)
reaper.GetSetMediaTrackInfo_String(t,'P_NAME','FunkyMoose isolated host checks',true)
reaper.SetMediaTrackInfo_Value(t,'B_MAINSEND',0)
reaper.GetSetProjectInfo(0,'PROJECT_SRATE',48000,true)
reaper.GetSetProjectInfo(0,'PROJECT_SRATE_USE',1,true)
reaper.GetSetProjectInfo_String(0,'RECORD_PATH',root,true)
reaper.Main_SaveProjectEx(0,root..'/host-checks.rpp',0)
local fx=reaper.TrackFX_AddByName(t,'VST3: Funky Moose Amp',false,1)
assert(fx>=0,'Development VST3 not found')
-- Optional state chunk previously saved by this host after a GUI mode choice.
local initial = io.open(root..'/initial-mode.rppchunk','r')
if initial then
 local chunk = initial:read('*a');initial:close()
 assert(reaper.SetTrackStateChunk(t,chunk,false))
 fx=0
end
local _,ident=reaper.TrackFX_GetNamedConfigParm(t,fx,'fx_ident'); record('plugin='..ident)
local function param(i,v) reaper.TrackFX_SetParamNormalized(t,fx,i,v) end
local function setEnvelopeActive(envelope, active)
 local ok, chunk = reaper.GetEnvelopeStateChunk(envelope,'',false)
 assert(ok)
 chunk = chunk:gsub('ACT %d+',active and 'ACT 1' or 'ACT 0')
 assert(reaper.SetEnvelopeStateChunk(envelope,chunk,false))
end
local function neutral()
 for _,i in ipairs({0,55,46}) do
  local envelope = reaper.GetFXEnvelope(t,fx,i,false)
  if envelope then setEnvelopeActive(envelope,false) end
 end
 reaper.TrackFX_SetEnabled(t,fx,true)
 for _,i in ipairs({0,1,2,4,11,14,24,28,32,36,48,50,55}) do param(i,0) end
 param(42,1);param(43,60/66);param(44,0);param(46,1)
 param(53,0);param(54,0)
end
neutral()
reaper.TrackFX_Show(t,fx,1)
local function pdc() local _,s=reaper.TrackFX_GetNamedConfigParm(t,fx,'pdc');return tonumber(s) end
local function render(label,expected)
 reaper.OnStopButton()
 assert(pdc()==expected,'Wrong mode before render')
 local _,chunk = reaper.GetTrackStateChunk(t,'',false)
 local saved=assert(io.open(root..'/'..label..'-track.rppchunk','w'));saved:write(chunk);saved:close()
 local f=assert(io.open(root..'/'..label..'-renders.tsv','w'))
 for _,case in ipairs({'neutral','dry','wet','blend25','blend50','blend75','internal_bypass','wrapper_bypass','host_bypass','master_off','internal_toggle','wrapper_toggle','blend_toggle'}) do
  neutral()
  if case~='neutral' then param(4,1);param(5,0.65);param(9,0.4) end
  if case=='dry' then param(46,0)
  elseif case=='blend25' then param(46,0.25)
  elseif case=='blend50' then param(46,0.5)
  elseif case=='blend75' then param(46,0.75)
  elseif case=='internal_bypass' then param(0,1)
  elseif case=='wrapper_bypass' then param(55,1)
  elseif case=='host_bypass' then reaper.TrackFX_SetEnabled(t,fx,false)
  elseif case=='master_off' then param(42,0) end
  local envelope
  if case=='internal_toggle' or case=='wrapper_toggle' or case=='blend_toggle' then
    local index = case=='internal_toggle' and 0 or case=='wrapper_toggle' and 55 or 46
    envelope = reaper.GetFXEnvelope(t,fx,index,true)
    assert(envelope,'No automation envelope')
    setEnvelopeActive(envelope,true)
    reaper.DeleteEnvelopePointRange(envelope,0,10)
    local initial = index==46 and 1 or 0
    reaper.InsertEnvelopePoint(envelope,0,initial,1,0,false,true)
    reaper.InsertEnvelopePoint(envelope,1.45,1-initial,1,0,false,true)
    reaper.InsertEnvelopePoint(envelope,1.7,initial,1,0,false,true)
    reaper.Envelope_SortPoints(envelope)
  end
  local item=reaper.AddMediaItemToTrack(t)
  local take=reaper.AddTakeToMediaItem(item)
  reaper.SetMediaItemTake_Source(take,reaper.PCM_Source_CreateFromFile(root..'/input.wav'))
  reaper.SetMediaItemInfo_Value(item,'D_LENGTH',3)
  reaper.SetMediaItemInfo_Value(item,'D_FADEINLEN',0)
  reaper.SetMediaItemInfo_Value(item,'D_FADEOUTLEN',0)
  reaper.SelectAllMediaItems(0,false);reaper.SetMediaItemSelected(item,true)
  -- Native DAW render, including its loaded VST3 wrapper and compensation.
  reaper.Main_OnCommand(40209,0) -- Apply track/take FX to items as new take
  local rendered=reaper.GetActiveTake(item)
  assert(rendered~=take,'Apply FX did not create an output take')
  local path=reaper.GetMediaSourceFileName(reaper.GetMediaItemTake_Source(rendered),'')
  f:write(case..'\t'..path..'\n');f:flush()
  record(label..' '..case..' pdc='..tostring(pdc())..' file='..path)
  reaper.DeleteTrackMediaItem(t,item)
  if envelope then
    reaper.DeleteEnvelopePointRange(envelope,0,10)
    local initial = case=='blend_toggle' and 1 or 0
    reaper.InsertEnvelopePoint(envelope,0,initial,1,0,false,true)
    reaper.Envelope_SortPoints(envelope)
  end
 end
 f:close();neutral();record('RENDER COMPLETE '..label)
 reaper.Main_SaveProjectEx(0,root..'/host-checks.rpp',0)
end
local last, previous = '', ''
local function loop()
 local c=io.open(root..'/command.txt','r');local cmd=c and c:read('*a') or '';if c then c:close() end
 if cmd~=last then
  last=cmd
  if cmd=='play' then reaper.OnPlayButton()
  elseif cmd=='stop' then reaper.OnStopButton()
  elseif cmd=='render_live' then render('live',18)
  elseif cmd=='render_studio' then render('studio',1036)
  elseif cmd=='quitpoll' then log:close();return end
 end
 local status='transport='..reaper.GetPlayState()..' pdc='..tostring(pdc())
 if status~=previous then record(status);previous=status end
 local f=assert(io.open(root..'/status.txt','w'));f:write(status..'\n');f:close()
 reaper.defer(loop)
end
loop()
