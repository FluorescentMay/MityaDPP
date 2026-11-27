from pytubefix import YouTube
from pytubefix import Playlist
from pytubefix.cli import on_progress

playlist_link = "https://www.youtube.com/playlist?list=PL2dXnsTC3f1Iu-wzCuBjgjwEC6jCYZ7hB"
playlist_vids = Playlist(playlist_link)
playlist_list = list(playlist_vids.video_urls)

link_output = "playlists.txt"

print(playlist_list)
