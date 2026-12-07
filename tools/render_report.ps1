param([string]$Root)
$ErrorActionPreference='Stop'
$docx=(Get-ChildItem (Join-Path $Root 'report') -Filter '*.docx' | Select-Object -First 1).FullName
$pdf=[System.IO.Path]::ChangeExtension($docx,'.pdf')
$word=New-Object -ComObject Word.Application
$word.Visible=$false
$word.DisplayAlerts=0
$document=$null
try {
 $document=$word.Documents.Open($docx)
 # Normalize the generated TOC to match the report typography.
 foreach($styleName in @('toc 1','toc 2','TOC 1','TOC 2')) {
  try {
   $s=$document.Styles.Item($styleName)
   $s.Font.Name='Times New Roman'; $s.Font.Size=14; $s.Font.Color=0
   $s.ParagraphFormat.SpaceBefore=0; $s.ParagraphFormat.SpaceAfter=0
   $s.ParagraphFormat.LineSpacingRule=1
  } catch {}
 }
 $document.Fields.Update()|Out-Null
 foreach($toc in $document.TablesOfContents){
  $toc.Update()
  $toc.Range.Font.Name='Times New Roman'
  $toc.Range.Font.Size=14
  $toc.Range.Font.Color=0
  $toc.Range.ParagraphFormat.SpaceBefore=0
  $toc.Range.ParagraphFormat.SpaceAfter=0
  $toc.Range.ParagraphFormat.LineSpacingRule=1
 }
 $document.Repaginate()
 foreach($toc in $document.TablesOfContents){$toc.UpdatePageNumbers()}
 # Personal properties were cleared by the DOCX generator.
 $document.Save()
 $document.ExportAsFixedFormat($pdf,17)
 Write-Output "PAGES=$($document.ComputeStatistics(2))"
 Write-Output 'DOCX and PDF saved'
} finally {
 if($null -ne $document){$document.Close(0)}
 $word.Quit()
 [System.Runtime.InteropServices.Marshal]::ReleaseComObject($word)|Out-Null
}
