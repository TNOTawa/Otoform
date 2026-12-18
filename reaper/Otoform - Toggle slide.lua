-- @description Otoform 切换滑音音符
-- @author TNOTawa
-- Bind this action in the MIDI editor. Channel 16 notes steer pitch only.
local editor = reaper.MIDIEditor_GetActive()
if not editor then return end
local take = reaper.MIDIEditor_GetTake(editor)
if not take or not reaper.TakeIsMIDI(take) then return end
local i = reaper.MIDI_EnumSelNotes(take, -1)
if i == -1 then return end
reaper.Undo_BeginBlock2(0)
while i >= 0 do
  local ok, _, _, _, _, ch = reaper.MIDI_GetNote(take, i)
  if ok then
    reaper.MIDI_SetNote(take, i, nil, nil, nil, nil, ch == 15 and 0 or 15, nil, nil, true)
  end
  i = reaper.MIDI_EnumSelNotes(take, i)
end
reaper.MIDI_Sort(take)
reaper.UpdateItemInProject(reaper.GetMediaItemTake_Item(take))
reaper.Undo_EndBlock2(0, "Otoform 切换滑音音符", 4)
