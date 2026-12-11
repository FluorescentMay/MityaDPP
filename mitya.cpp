#include <iostream>
#include <time.h>
#include <fstream>
#include <cstdlib>
#include <string>
#include <vector>
#include <algorithm>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <opencv2/opencv.hpp>
#include <dpp/dpp.h>
#include <dpp/unicode_emoji.h>
#include <sstream>
#include <unistd.h>
#include <sys/wait.h>

using json = nlohmann::json;

int main() {
    srand(time(0));

    const char* const PURPLE = "\033[1;35m";
    std::cout << PURPLE << R"(
        .+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.
       (    ooo        ooooo  o8o      .                             )
        )   `88.       .888'  `"'    .o8                            (
       (     888b     d'888  oooo  .o888oo oooo    ooo  .oooo.       )
        )    8 Y88. .P  888  `888    888    `88.  .8'  `P  )88b     (
       (     8  `888'   888   888    888     `88..8'    .oP"888      )
        )    8    Y     888   888    888 .    `888'    d8(  888     (
       (    o8o        o888o o888o   "888"     .8'     `Y888""8o     )
        )                                  .o..P'                   (
       (                                   `Y8P'                     )
        "+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"+.+"
    )" << '\n';
    json reader;

    std::ifstream reading("token.json", std::ifstream::binary);
    reading >> reader;
    const auto &token = reader["token"];

    dpp::cluster bot(token, dpp::i_default_intents | dpp::i_message_content);

    /* --------------- M E S S A G E L I S T E N E R --------------- */
    bot.on_message_create([&bot](const dpp::message_create_t& event) {
        if (event.msg.author.is_bot() || event.msg.content.empty()) {
            return;
        }
        else if (dpp::lowercase(event.msg.content).find("idea") != std::string::npos) {
            bot.message_add_reaction(event.msg.id, event.msg.channel_id, dpp::unicode_emoji::bulb);
            //event.reply("I got an idea!", true);
        }
        else if (dpp::lowercase(event.msg.content).find(".r") != std::string::npos) {
            int roll = rand() % 101;
            std::string rolled  = std::to_string(roll);
            event.reply("You've rolled " + rolled + "!!! <:MityaIdea:1578283103334563970>", true);
        }
        else if (dpp::lowercase(event.msg.content).find("nicole") != std::string::npos) {
            dpp::webhook wh("https://discord.com/api/webhooks/1577558529592656076/xP2KhPamUQ5K3WAf1yQGO1s0wqOEk127R3UNptPY7F-y-m4JbSezDXCaqzvxIzGosFSw");
            bot.execute_webhook(wh, dpp::message("Hi"));
        }
    });

    /* --------------- S L A S H C O M M A N D S --------------- */
    bot.on_slashcommand([&bot](const dpp::slashcommand_t& event) {
        if (event.command.get_command_name() == "quote") {
            dpp::user target_user = event.command.get_issuing_user();
            /* --------------- T E X  T --------------- */
            std::string user_input = std::get<std::string>(event.get_parameter("user_input"));
            std::string user_quote = target_user.get_mention() + "'s quote:";
            std::string text = user_input;

            std::istringstream words(text);
            std::string word;
            std::string wrappedSentence;

            /* --------------- Q U O T E --------------- */
            std::string imagePath = "./images/quote";
            std::vector<std::string> images;

            for (const auto & entry : std::filesystem::directory_iterator(imagePath)) {
                images.push_back(entry.path().string());
            }
            // randomify
            std::mt19937 gen{std::random_device{}()};
            std::uniform_int_distribution<std::size_t> dist(0, images.size() - 1);
            int randomIndex = dist(gen);
            std::string randomImage = images[randomIndex];

            cv::Mat image = cv::imread(randomImage, cv::IMREAD_UNCHANGED);
            size_t currentLineLength = 0;
            int imgWidth = image.size().width / 12;
            size_t maxWidth = imgWidth;

            while (words >> word) {
                if (currentLineLength > 0) {
                    if (currentLineLength + 1 + word.length() > maxWidth) {
                        wrappedSentence += '\n';
                        currentLineLength = 0;
                    } else {
                        wrappedSentence += ' ';
                        currentLineLength += 1;
                    }
                }
                wrappedSentence += word;
                currentLineLength += word.length();
            }
            //int textX = (image.cols - text.length()) / 2;
            // cv::putText(image, text, org, fontFace, fontScale, color, thickness, lineType);
            cv::putText(
                image,
                wrappedSentence,
                cv::Point(10, 30),
                cv::FONT_HERSHEY_TRIPLEX,
                0.8, // scale
                cv::Scalar(93, 0, 156), // colour
                2, // text thiccness
                cv::LINE_AA
            );
            cv::imwrite("./output/mityaoutput.png", image);
            cv::waitKey(0);

            dpp::message msg(event.command.channel_id, user_quote);
            msg.add_file("./output/mityaoutput.png", dpp::utility::read_file("./output/mityaoutput.png"));

            event.reply(msg);
        }
        else if (event.command.get_command_name() == "download") {
            std::string user_inputurl = std::get<std::string>(event.get_parameter("user_inputurl"));
            event.thinking();
            std::string texturl = user_inputurl;

            std::thread([event, texturl]() {
                std::string outputTemplate = "video";
                std::string fullPath = "./output" + outputTemplate;
                std::filesystem::path videoPath = "./output/video.mp4";

                pid_t pid = fork();

                if (pid == 0) {
                    std::vector<std::string> args = {
                        "yt-dlp",
                        "--max-filesize", "20M",
                        "-f", "bestvideo[ext=mp4]+bestaudio[ext=m4a]/best[ext=mp4]/best",
                        "-P", "./output",
                        "-o", outputTemplate,
                        "--",
                        texturl
                    };

                    std::vector<char*> c_args;
                    for (auto& arg : args) {
                        c_args.push_back(&arg[0]);
                    }
                    c_args.push_back(nullptr);

                    execvp(c_args[0], c_args.data());
                    _exit(1);
                } else if (pid > 0) {
                    int status;
                    waitpid(pid, &status, 0);

                    if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
                        std::error_code ec;
                        std::uintmax_t videoSize = std::filesystem::file_size(videoPath, ec);
                        constexpr std::uintmax_t MAX_SIZE = 20ULL * 1024 * 1024;

                        if (ec || videoSize > MAX_SIZE) {
                            event.edit_original_response(dpp::message("Sorry friend! No can do. The video file size is way too large!! <:MityaPray:1568885882629394542>"));
                            std::filesystem::remove(videoPath, ec);
                        } else {
                            dpp::message urlmsg(event.command.channel_id, "Download finish!!! <:Mitya_div1:1570679997377552455><:Mitya_div2:1570679998958927924><:Mitya_div3:1570680000603103333><:Mitya_div4:1570680002788462602>\nOriginal Link: <" + texturl + ">");
                            urlmsg.add_file("./output/video.mp4", dpp::utility::read_file("./output/video.mp4"));
                            event.edit_original_response(dpp::message(urlmsg));
                            std::filesystem::remove(videoPath, ec);
                        }
                    } else {
                        event.edit_original_response(dpp::message("Seems like you didn't send a proper link <:MityaConfused:1579767285932097616>"));
                    }
                }
            }).detach();
        }
        else if (event.command.get_command_name() == "music") {
            std::fstream file("yuanshenmusic.txt");
            std::vector<std::string> lines;
            std::string line;

            while (std::getline(file, line)) {
                lines.push_back(line);
            }

            if (!lines.empty()) {
                std::mt19937 rng(std::random_device{}());
                std::uniform_int_distribution<std::size_t> dist(0, lines.size() - 1);

                std::string chosen_music = lines[dist(rng)];
                std::size_t pos = chosen_music.find("youtube");

                if (pos != std::string::npos) {
                    chosen_music[pos] = 'k';
                }
                event.reply(chosen_music);
            }
        }
        else if (event.command.get_command_name() == "hi") {
            dpp::user target_user = event.command.get_issuing_user();

            dpp::embed embed = dpp::embed()
            .set_color(0x8256FF)
            .set_title("Mitya C++ Commands")
            //.set_author("Mitya", "https://genshin-impact.fandom.com/wiki/Mitya", "https://static.wikia.nocookie.net/gensin-impact/images/f/fd/Mitya_Icon.png/revision/latest?cb=20260812125544")
            .set_description("Good morning, " + target_user.get_mention() + "! Wait, is it morning? Ah, doesn't matter! Anyway, please step into my office... Great, sit right here. Someone will be right with you. Just tell them you're Mitya, an expert from the Energy Commission. Got that? Okay, bye bye!")
            .set_image("https://static.wikia.nocookie.net/gensin-impact/images/c/c2/Version_7.2_Event_Calendar_Wallpaper.png/revision/latest/scale-to-width-down/1000?cb=20261027042026")
            .add_field (
                "Slash Commands",
                "`/music` - Random Genshin Impact music\n`/quote` - Make a quote with random Mitya images! (Still WIP)\n`/guess` - Guess a character from a silhouette! (Still WIP)"
            )
            .add_field (
                "Text Commands",
                "`.r` - Roll a number through 1 to 100!"
            );

            dpp::message emsg(event.command.channel_id, embed);
            event.reply(emsg);
        }
        else if (event.command.get_command_name() == "enkanetwork") {
            std::string user_uid = std::get<std::string>(event.get_parameter("user_uid"));
            event.thinking();
            std::string Endpoint = "https://enka.network/api/uid/";
            std::string completeURL = Endpoint + user_uid;

            bot.request(completeURL, dpp::m_get, [event](const dpp::http_request_completion_t& cc) {
                if (cc.status != 200) {
                    event.edit_original_response(dpp::message("Uh oh status code returned with <:MityaConfused:1579767285932097616>" + std::to_string(cc.status)));
                    return;
                }
                try {
                    json data = json::parse(cc.body);

                    // User data
                    std::string nickname = data["playerInfo"].value("nickname", "Unknown");
                    int ar_level = data["playerInfo"].value("level", 0);
                    int world_level = data["playerInfo"].value("worldLevel", 0);
                    std::string signature = data["playerInfo"].value("signature", "");
                    // int ttl = data.value("ttl", 60);

                    dpp::embed enkaembed = dpp::embed()
                    .set_color(dpp::colors::blurple)
                    .set_title(nickname + " (AR " + std::to_string(ar_level) + ")")
                    .set_description(signature)
                    .add_field("World Level", std::to_string(world_level), true);
                    //.add_field("Cache TTL", std::to_string(ttl) + "s", true);


                    event.edit_original_response(dpp::message(event.command.channel_id, enkaembed));
                } catch (const std::exception& e) {
                    event.edit_original_response(dpp::message("JSON parse error..."));
                }
            },
            "",
            "application/json",
            {
                {"User-Agent", "MityaDPP/1.0"}
            }
            );
        }
        else if (event.command.get_command_name() == "guess") {
            dpp::embed gembed = dpp::embed()
            .set_title("Hard Coded Testing")
            .set_image("attachment://char3.png")
            .set_color(0x919FFF);

            dpp::message qmsg(event.command.channel_id, gembed);
            qmsg.add_file("char3.png", dpp::utility::read_file("./images/guess/char3.png"));

            qmsg.add_component(
                dpp::component().add_component(
                    dpp::component()
                    .set_label("Mitya")
                    .set_style(dpp::cos_primary)
                    .set_id("3")
                )
                .add_component (
                    dpp::component()
                    .set_label("Odette")
                    .set_style(dpp::cos_primary)
                    .set_id("4")
                )
                .add_component (
                    dpp::component()
                    .set_label("Ronova?")
                    .set_style(dpp::cos_primary)
                    .set_id("666")
                )
            );
            event.reply(qmsg);
        }
    });

    bot.on_button_click([&bot](const dpp::button_click_t& event) {
        if (event.custom_id == "3") {
            event.reply(dpp::ir_update_message, "Hey its me! Good job");
        } else if (event.custom_id == "666") {
            event.reply(dpp::ir_update_message, "...\nhttps://cdn.discordapp.com/attachments/1226821071655800902/1577993401167515678/db623f6512d27bf7d16d07c2d182657d.png?ex=6b129460&is=6b1142e0&hm=f1cff4e36be08df8c2162d14fc378f9674afcc762a99f245a02d1a09aa47a024&");
        } else {
            event.reply(dpp::ir_update_message, "Hmm is my distinctive curly hhair not enough?");
        }
    });

    bot.on_ready([&bot](const dpp::ready_t& event) {
        if (dpp::run_once<struct register_bot_commands>()) {

            dpp::slashcommand hicommand("hi", "commands list!", bot.me.id);
            dpp::slashcommand musiccommand("music", "random Genshin Impact music!", bot.me.id);
            dpp::slashcommand guesscommand("guess", "still testingggg", bot.me.id);
            dpp::slashcommand enkacommand("enkanetwork", "fetch your Genshin profile", bot.me.id);
            enkacommand.add_option(
                dpp::command_option(dpp::co_string, "user_uid", "enter Genshin UID", true)
            );
            dpp::slashcommand downloadcommand("download", "download YT vdeo as MP4", bot.me.id);
            downloadcommand.add_option(
                dpp::command_option(dpp::co_string, "user_inputurl", "enter link", true)
            );
            dpp::slashcommand newcommand("quote", "make a quote with random mitya images!", bot.me.id);
            newcommand.add_option(
                dpp::command_option(dpp::co_string, "user_input", "put something idek", true)
            );

            bot.global_bulk_command_create({
                newcommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel}),
                hicommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel}),
                downloadcommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel}),
                guesscommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel}),
                enkacommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel}),
                musiccommand.set_interaction_contexts({dpp::itc_guild, dpp::itc_bot_dm, dpp::itc_private_channel})
            });
        }
        bot.set_presence(dpp::presence(dpp::ps_idle, dpp::at_watching, "a Korolevskiy Theatre performance..."));
    });

    bot.start(dpp::st_wait);
    return 0;
}
